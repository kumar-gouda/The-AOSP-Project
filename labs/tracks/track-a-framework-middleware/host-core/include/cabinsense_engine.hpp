#pragma once

#include "listener_registry.hpp"
#include "ring_buffer.hpp"
#include "vhal_property_ids.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <unordered_map>

namespace aosp::cabinsense {

using aosp::mastery::ITelemetryListener;
using aosp::mastery::ListenerRegistry;
using aosp::mastery::RingBuffer;
using aosp::mastery::TelemetrySample;

enum class AlertLevel : std::int32_t {
    kNone = 0,
    kInfo = 1,
    kWarn = 2,
    kCritical = 3,
};

constexpr std::int32_t toInt32(AlertLevel level) noexcept {
    return static_cast<std::int32_t>(level);
}

/**
 * @brief Thread-safe host mock mirroring FakeVehicleHardware's property map.
 *
 * Only registered INT32 property IDs can be read or written; unknown IDs
 * fail cleanly without throwing exceptions (-fno-exceptions safe).
 */
class MockVehiclePropertyStore {
public:
    MockVehiclePropertyStore() {
        m_int32_props.emplace(kVendorDriverAlertLevel, toInt32(AlertLevel::kNone));
    }

    MockVehiclePropertyStore(const MockVehiclePropertyStore&) = delete;
    MockVehiclePropertyStore& operator=(const MockVehiclePropertyStore&) = delete;
    MockVehiclePropertyStore(MockVehiclePropertyStore&&) = delete;
    MockVehiclePropertyStore& operator=(MockVehiclePropertyStore&&) = delete;

    bool registerInt32Property(std::int32_t prop_id, std::int32_t initial_value) {
        if (extractType(prop_id) != vhal_bits::kTypeInt32) {
            return false;
        }
        std::lock_guard<std::mutex> lock(m_mutex);
        const auto [it, inserted] = m_int32_props.emplace(prop_id, initial_value);
        (void)it;
        return inserted;
    }

    bool setInt32Property(std::int32_t prop_id, std::int32_t value) {
        std::lock_guard<std::mutex> lock(m_mutex);
        const auto it = m_int32_props.find(prop_id);
        if (it == m_int32_props.end()) {
            return false;
        }
        it->second = value;
        return true;
    }

    [[nodiscard]] std::optional<std::int32_t> getInt32Property(std::int32_t prop_id) const {
        std::lock_guard<std::mutex> lock(m_mutex);
        const auto it = m_int32_props.find(prop_id);
        if (it == m_int32_props.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    [[nodiscard]] bool hasProperty(std::int32_t prop_id) const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_int32_props.find(prop_id) != m_int32_props.end();
    }

private:
    mutable std::mutex m_mutex;
    std::unordered_map<std::int32_t, std::int32_t> m_int32_props;
};

/**
 * @brief Host-first CabinSense middleware engine combining Core c02 primitives
 *        (RingBuffer + ListenerRegistry) with a mock VHAL property store.
 *
 * Lock-safety rule: m_ring, m_store, and m_registry are never held nested.
 */
class CabinSenseEngine {
public:
    explicit CabinSenseEngine(
        std::shared_ptr<MockVehiclePropertyStore> store,
        std::size_t ring_capacity = 64U)
        : m_store(std::move(store)),
          m_ring(ring_capacity) {}

    [[nodiscard]] static AlertLevel evaluateAlertLevel(const TelemetrySample& sample) noexcept {
        if (!std::isfinite(sample.cabin_temp_c) || !std::isfinite(sample.vehicle_speed_kph)) {
            return AlertLevel::kNone;
        }
        if (sample.cabin_temp_c >= 45.0f ||
            (sample.cabin_temp_c >= 40.0f && sample.vehicle_speed_kph >= 100.0f)) {
            return AlertLevel::kCritical;
        }
        if (sample.cabin_temp_c >= 35.0f || sample.vehicle_speed_kph >= 120.0f) {
            return AlertLevel::kWarn;
        }
        if (sample.cabin_temp_c >= 30.0f || sample.vehicle_speed_kph >= 80.0f) {
            return AlertLevel::kInfo;
        }
        return AlertLevel::kNone;
    }

    /**
     * @brief Evaluates alert level, buffers sample when ring is active (push_overwrite
     *        returns false after stop()), updates VHAL mock store, and notifies
     *        registered listeners outside any internal lock.
     */
    AlertLevel ingestSample(TelemetrySample sample) {
        const AlertLevel level = evaluateAlertLevel(sample);
        sample.alert_level = toInt32(level);

        (void)m_ring.push_overwrite(sample);

        if (m_store) {
            (void)m_store->setInt32Property(kVendorDriverAlertLevel, sample.alert_level);
        }

        (void)m_registry.notify(sample);
        return level;
    }

    [[nodiscard]] std::optional<TelemetrySample> drainSample() {
        return m_ring.pop();
    }

    [[nodiscard]] std::optional<std::int32_t> latestAlertLevel() const {
        if (!m_store) {
            return std::nullopt;
        }
        return m_store->getInt32Property(kVendorDriverAlertLevel);
    }

    [[nodiscard]] std::size_t bufferedCount() const noexcept {
        return m_ring.size();
    }

    void subscribe(const std::shared_ptr<ITelemetryListener>& listener) {
        m_registry.subscribe(listener);
    }

    void unsubscribe(const ITelemetryListener* listener) {
        m_registry.unsubscribe(listener);
    }

    [[nodiscard]] std::size_t listenerCount() const {
        return m_registry.listenerCount();
    }

    void stop() noexcept {
        m_ring.stop();
    }

private:
    std::shared_ptr<MockVehiclePropertyStore> m_store;
    RingBuffer<TelemetrySample> m_ring;
    ListenerRegistry m_registry;
};

} // namespace aosp::cabinsense

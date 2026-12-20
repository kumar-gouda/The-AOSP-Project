#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace aosp::mastery {

/**
 * @brief CabinSense telemetry sample shared across Core and Track A labs.
 */
struct TelemetrySample {
    std::uint64_t timestamp_ms{0U};
    std::int32_t alert_level{0}; // 0=NONE, 1=INFO, 2=WARN, 3=CRITICAL
    float cabin_temp_c{22.0f};
    float vehicle_speed_kph{0.0f};
};

class ITelemetryListener {
public:
    virtual ~ITelemetryListener() = default;
    virtual void onTelemetry(const TelemetrySample& sample) = 0;
};

/**
 * @brief Thread-safe listener registry using std::weak_ptr.
 *
 * Design rules mirrored from production AOSP native services:
 * 1. Never store raw owning/non-owning listener pointers (prevents UAF).
 * 2. Prune expired weak_ptr entries automatically during notify() / count().
 * 3. Snapshot live shared_ptrs under the lock, then RELEASE the mutex before
 *    invoking callbacks (prevents re-entrant deadlock).
 */
class ListenerRegistry {
public:
    ListenerRegistry() = default;
    ~ListenerRegistry() = default;

    ListenerRegistry(const ListenerRegistry&) = delete;
    ListenerRegistry& operator=(const ListenerRegistry&) = delete;
    ListenerRegistry(ListenerRegistry&&) = delete;
    ListenerRegistry& operator=(ListenerRegistry&&) = delete;

    void subscribe(const std::shared_ptr<ITelemetryListener>& listener) {
        if (!listener) {
            return;
        }
        std::lock_guard<std::mutex> lock(m_mutex);
        pruneExpiredLocked();
        const auto it = std::find_if(
            m_listeners.begin(),
            m_listeners.end(),
            [&listener](const std::weak_ptr<ITelemetryListener>& entry) {
                const auto existing = entry.lock();
                return existing && existing.get() == listener.get();
            });
        if (it == m_listeners.end()) {
            m_listeners.emplace_back(listener);
        }
    }

    void unsubscribe(const ITelemetryListener* listener) {
        if (!listener) {
            return;
        }
        std::lock_guard<std::mutex> lock(m_mutex);
        m_listeners.erase(
            std::remove_if(
                m_listeners.begin(),
                m_listeners.end(),
                [listener](const std::weak_ptr<ITelemetryListener>& entry) {
                    const auto existing = entry.lock();
                    return !existing || existing.get() == listener;
                }),
            m_listeners.end());
    }

    /**
     * @brief Dispatches sample to all live listeners outside the mutex.
     * @return Number of live listeners notified.
     */
    std::size_t notify(const TelemetrySample& sample) {
        std::vector<std::shared_ptr<ITelemetryListener>> snapshot;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            snapshot.reserve(m_listeners.size());
            m_listeners.erase(
                std::remove_if(
                    m_listeners.begin(),
                    m_listeners.end(),
                    [&snapshot](const std::weak_ptr<ITelemetryListener>& entry) {
                        auto locked = entry.lock();
                        if (!locked) {
                            return true;
                        }
                        snapshot.push_back(std::move(locked));
                        return false;
                    }),
                m_listeners.end());
        }

        for (const auto& listener : snapshot) {
            listener->onTelemetry(sample);
        }
        return snapshot.size();
    }

    [[nodiscard]] std::size_t listenerCount() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        pruneExpiredLocked();
        return m_listeners.size();
    }

private:
    void pruneExpiredLocked() const {
        m_listeners.erase(
            std::remove_if(
                m_listeners.begin(),
                m_listeners.end(),
                [](const std::weak_ptr<ITelemetryListener>& entry) {
                    return entry.expired();
                }),
            m_listeners.end());
    }

    mutable std::mutex m_mutex;
    mutable std::vector<std::weak_ptr<ITelemetryListener>> m_listeners;
};

} // namespace aosp::mastery

#include <gtest/gtest.h>
#include "cabinsense_engine.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <thread>

using namespace aosp::cabinsense;

namespace {

class CountingListener final : public ITelemetryListener {
public:
    void onTelemetry(const TelemetrySample& sample) override {
        m_last_alert.store(sample.alert_level);
        m_events.fetch_add(1U);
    }

    [[nodiscard]] std::size_t events() const noexcept {
        return m_events.load();
    }

    [[nodiscard]] std::int32_t lastAlert() const noexcept {
        return m_last_alert.load();
    }

private:
    std::atomic<std::size_t> m_events{0U};
    std::atomic<std::int32_t> m_last_alert{0};
};

} // namespace

TEST(CabinSenseHostCoreTest, VhalPropertyIdBitComposition) {
    EXPECT_EQ(kVendorDriverAlertLevel, 0x21400101);
    EXPECT_EQ(extractGroup(kVendorDriverAlertLevel), vhal_bits::kGroupVendor);
    EXPECT_EQ(extractArea(kVendorDriverAlertLevel), vhal_bits::kAreaGlobal);
    EXPECT_EQ(extractType(kVendorDriverAlertLevel), vhal_bits::kTypeInt32);
    EXPECT_EQ(extractUniqueId(kVendorDriverAlertLevel), 0x0101U);
}

TEST(CabinSenseHostCoreTest, MockVehicleStoreRejectsInvalidOrUnknownProperties) {
    MockVehiclePropertyStore store;
    EXPECT_TRUE(store.hasProperty(kVendorDriverAlertLevel));
    EXPECT_EQ(store.getInt32Property(kVendorDriverAlertLevel), std::optional<std::int32_t>{0});

    constexpr std::int32_t kUnknownProp = 0x21409999;
    EXPECT_FALSE(store.hasProperty(kUnknownProp));
    EXPECT_FALSE(store.setInt32Property(kUnknownProp, 5));
    EXPECT_FALSE(store.getInt32Property(kUnknownProp).has_value());

    // Reject non-INT32 property registration (e.g., FLOAT type = 0x00600000).
    constexpr std::int32_t kFloatProp = makePropertyId(
        vhal_bits::kGroupVendor, vhal_bits::kAreaGlobal, 0x00600000U, 0x0102U);
    EXPECT_FALSE(store.registerInt32Property(kFloatProp, 1));
}

TEST(CabinSenseHostCoreTest, AlertLevelThresholds) {
    EXPECT_EQ(CabinSenseEngine::evaluateAlertLevel(TelemetrySample{1U, 0, 22.0f, 30.0f}), AlertLevel::kNone);
    EXPECT_EQ(CabinSenseEngine::evaluateAlertLevel(TelemetrySample{2U, 0, 30.0f, 40.0f}), AlertLevel::kInfo);
    EXPECT_EQ(CabinSenseEngine::evaluateAlertLevel(TelemetrySample{3U, 0, 24.0f, 80.0f}), AlertLevel::kInfo);
    EXPECT_EQ(CabinSenseEngine::evaluateAlertLevel(TelemetrySample{4U, 0, 35.0f, 50.0f}), AlertLevel::kWarn);
    EXPECT_EQ(CabinSenseEngine::evaluateAlertLevel(TelemetrySample{5U, 0, 24.0f, 120.0f}), AlertLevel::kWarn);
    EXPECT_EQ(CabinSenseEngine::evaluateAlertLevel(TelemetrySample{6U, 0, 40.0f, 100.0f}), AlertLevel::kCritical);
    EXPECT_EQ(CabinSenseEngine::evaluateAlertLevel(TelemetrySample{7U, 0, 46.0f, 0.0f}), AlertLevel::kCritical);
}

TEST(CabinSenseHostCoreTest, IngestUpdatesPropertyStoreBufferAndListeners) {
    auto store = std::make_shared<MockVehiclePropertyStore>();
    CabinSenseEngine engine(store, 2U);

    auto listener = std::make_shared<CountingListener>();
    engine.subscribe(listener);

    EXPECT_EQ(engine.ingestSample(TelemetrySample{10U, 0, 22.0f, 20.0f}), AlertLevel::kNone);
    EXPECT_EQ(engine.ingestSample(TelemetrySample{20U, 0, 36.0f, 60.0f}), AlertLevel::kWarn);
    // Third sample exceeds capacity=2; oldest sample is evicted cleanly.
    EXPECT_EQ(engine.ingestSample(TelemetrySample{30U, 0, 46.0f, 10.0f}), AlertLevel::kCritical);

    EXPECT_EQ(engine.bufferedCount(), std::size_t{2});
    EXPECT_EQ(engine.latestAlertLevel(), std::optional<std::int32_t>{toInt32(AlertLevel::kCritical)});
    EXPECT_EQ(listener->events(), std::size_t{3});
    EXPECT_EQ(listener->lastAlert(), toInt32(AlertLevel::kCritical));

    const auto oldest_remaining = engine.drainSample();
    ASSERT_TRUE(oldest_remaining.has_value());
    EXPECT_EQ(oldest_remaining->timestamp_ms, 20U);
    EXPECT_EQ(oldest_remaining->alert_level, toInt32(AlertLevel::kWarn));
}

TEST(CabinSenseHostCoreTest, ExpiredListenerAutoPrunedSafely) {
    auto store = std::make_shared<MockVehiclePropertyStore>();
    CabinSenseEngine engine(store);

    {
        auto transient = std::make_shared<CountingListener>();
        engine.subscribe(transient);
        EXPECT_EQ(engine.listenerCount(), std::size_t{1});
    }

    EXPECT_EQ(engine.ingestSample(TelemetrySample{1U, 0, 45.0f, 10.0f}), AlertLevel::kCritical);
    EXPECT_EQ(engine.listenerCount(), std::size_t{0});
}

TEST(CabinSenseHostCoreTest, ConcurrentIngestReadAndSubscribe) {
    auto store = std::make_shared<MockVehiclePropertyStore>();
    CabinSenseEngine engine(store, 16U);
    constexpr std::size_t iterations = 200U;

    std::thread producer([&]() {
        for (std::size_t i = 0U; i < iterations; ++i) {
            const float temp = 20.0f + static_cast<float>(i % 30U);
            const float speed = static_cast<float>((i * 3U) % 140U);
            (void)engine.ingestSample(TelemetrySample{i, 0, temp, speed});
        }
    });

    std::thread reader([&]() {
        for (std::size_t i = 0U; i < iterations; ++i) {
            (void)engine.latestAlertLevel();
            (void)engine.drainSample();
            std::this_thread::yield();
        }
    });

    std::thread subscriber([&]() {
        for (std::size_t i = 0U; i < iterations; ++i) {
            auto listener = std::make_shared<CountingListener>();
            engine.subscribe(listener);
            std::this_thread::yield();
            engine.unsubscribe(listener.get());
        }
    });

    producer.join();
    reader.join();
    subscriber.join();

    EXPECT_EQ(engine.listenerCount(), std::size_t{0});
    EXPECT_TRUE(engine.latestAlertLevel().has_value());
}

TEST(CabinSenseHostCoreTest, IngestAfterStopPreservesBufferedSamples) {
    auto store = std::make_shared<MockVehiclePropertyStore>();
    CabinSenseEngine engine(store, 4U);

    engine.ingestSample(TelemetrySample{1U, 0, 25.0f, 10.0f});
    engine.ingestSample(TelemetrySample{2U, 0, 26.0f, 20.0f});
    engine.ingestSample(TelemetrySample{3U, 0, 27.0f, 30.0f});
    ASSERT_EQ(engine.bufferedCount(), std::size_t{3});

    engine.stop();
    EXPECT_EQ(engine.bufferedCount(), std::size_t{3});

    (void)engine.ingestSample(TelemetrySample{4U, 0, 28.0f, 40.0f});
    (void)engine.ingestSample(TelemetrySample{5U, 0, 29.0f, 50.0f});
    (void)engine.ingestSample(TelemetrySample{6U, 0, 30.0f, 60.0f});
    EXPECT_EQ(engine.bufferedCount(), std::size_t{3});

    const auto s1 = engine.drainSample();
    const auto s2 = engine.drainSample();
    const auto s3 = engine.drainSample();
    ASSERT_TRUE(s1.has_value());
    ASSERT_TRUE(s2.has_value());
    ASSERT_TRUE(s3.has_value());
    EXPECT_EQ(s1->timestamp_ms, 1U);
    EXPECT_EQ(s2->timestamp_ms, 2U);
    EXPECT_EQ(s3->timestamp_ms, 3U);
}

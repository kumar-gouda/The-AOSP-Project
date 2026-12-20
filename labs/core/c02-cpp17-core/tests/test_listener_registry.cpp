#include <gtest/gtest.h>
#include "listener_registry.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

using namespace aosp::mastery;

namespace {

class RecordingListener final : public ITelemetryListener {
public:
    void onTelemetry(const TelemetrySample& sample) override {
        m_last_alert.store(sample.alert_level);
        m_count.fetch_add(1U);
    }

    [[nodiscard]] std::size_t count() const noexcept {
        return m_count.load();
    }

    [[nodiscard]] std::int32_t lastAlert() const noexcept {
        return m_last_alert.load();
    }

private:
    std::atomic<std::size_t> m_count{0U};
    std::atomic<std::int32_t> m_last_alert{0};
};

class SelfUnsubscribingListener final : public ITelemetryListener {
public:
    explicit SelfUnsubscribingListener(ListenerRegistry& registry)
        : m_registry(registry) {}

    void onTelemetry(const TelemetrySample& /*sample*/) override {
        m_called.store(true);
        m_registry.unsubscribe(this);
    }

    [[nodiscard]] bool called() const noexcept {
        return m_called.load();
    }

private:
    ListenerRegistry& m_registry;
    std::atomic<bool> m_called{false};
};

} // namespace

TEST(ListenerRegistryTest, NotifyAndAutoPruneExpiredListeners) {
    ListenerRegistry registry;
    auto persistent = std::make_shared<RecordingListener>();
    registry.subscribe(persistent);

    {
        auto transient = std::make_shared<RecordingListener>();
        registry.subscribe(transient);
        EXPECT_EQ(registry.listenerCount(), std::size_t{2});
        EXPECT_EQ(registry.notify(TelemetrySample{1U, 2, 24.5f, 60.0f}), std::size_t{2});
        EXPECT_EQ(transient->count(), std::size_t{1});
    }

    // transient expired — notify() should prune it cleanly without crashing.
    EXPECT_EQ(registry.notify(TelemetrySample{2U, 3, 25.0f, 80.0f}), std::size_t{1});
    EXPECT_EQ(registry.listenerCount(), std::size_t{1});
    EXPECT_EQ(persistent->count(), std::size_t{2});
    EXPECT_EQ(persistent->lastAlert(), 3);
}

TEST(ListenerRegistryTest, DuplicateSubscribeIgnored) {
    ListenerRegistry registry;
    auto listener = std::make_shared<RecordingListener>();
    registry.subscribe(listener);
    registry.subscribe(listener);
    EXPECT_EQ(registry.listenerCount(), std::size_t{1});
    EXPECT_EQ(registry.notify(TelemetrySample{1U, 1, 21.0f, 0.0f}), std::size_t{1});
    EXPECT_EQ(listener->count(), std::size_t{1});
}

TEST(ListenerRegistryTest, UnsubscribeInsideCallbackDoesNotDeadlock) {
    ListenerRegistry registry;
    auto self_removing = std::make_shared<SelfUnsubscribingListener>(registry);
    registry.subscribe(self_removing);

    EXPECT_EQ(registry.notify(TelemetrySample{1U, 1, 22.0f, 10.0f}), std::size_t{1});
    EXPECT_TRUE(self_removing->called());
    EXPECT_EQ(registry.listenerCount(), std::size_t{0});
}

TEST(ListenerRegistryTest, ConcurrentSubscribeNotifyAndDestroy) {
    ListenerRegistry registry;
    constexpr std::size_t iterations = 200U;

    std::thread subscriber([&]() {
        for (std::size_t i = 0U; i < iterations; ++i) {
            auto listener = std::make_shared<RecordingListener>();
            registry.subscribe(listener);
            std::this_thread::yield();
            registry.unsubscribe(listener.get());
        }
    });

    std::thread notifier([&]() {
        for (std::size_t i = 0U; i < iterations; ++i) {
            registry.notify(TelemetrySample{i, static_cast<std::int32_t>(i % 4U), 22.0f, 40.0f});
            std::this_thread::yield();
        }
    });

    subscriber.join();
    notifier.join();
    EXPECT_EQ(registry.listenerCount(), std::size_t{0});
}

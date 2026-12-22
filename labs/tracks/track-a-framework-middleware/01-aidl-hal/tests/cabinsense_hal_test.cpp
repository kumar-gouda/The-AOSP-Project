/**
 * @file cabinsense_hal_test.cpp
 * @brief VTS-style native libbinder_ndk GTest client for ICabinSense/default.
 *
 * Exercises real cross-process Binder IPC on Cuttlefish:
 *   - Service lookup via AServiceManager_waitForService
 *   - getAlertLevel / setMonitoringEnabled / isMonitoringEnabled round-trip
 *   - Bounds validation (rejects out-of-range alert levels)
 *   - Asynchronous oneway ICabinSenseCallback delivery + unregisterCallback
 *
 * Run on target (Linux KVM AOSP host):
 *   adb root && adb shell /data/nativetest64/vendor/cabinsense_hal_test/cabinsense_hal_test
 *   (or via `atest cabinsense_hal_test`)
 */

#include <aidl/android/hardware/cabinsense/BnCabinSenseCallback.h>
#include <aidl/android/hardware/cabinsense/ICabinSense.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <gtest/gtest.h>

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>

namespace {

using aidl::android::hardware::cabinsense::BnCabinSenseCallback;
using aidl::android::hardware::cabinsense::ICabinSense;

class TestCallback final : public BnCabinSenseCallback {
public:
    ::ndk::ScopedAStatus onAlertChanged(int32_t in_level) override {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_last_level = in_level;
            m_received = true;
        }
        m_cv.notify_all();
        return ::ndk::ScopedAStatus::ok();
    }

    bool waitForAlert(int32_t expected, std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(m_mutex);
        return m_cv.wait_for(
            lock, timeout, [this, expected]() { return m_received && m_last_level == expected; });
    }

private:
    std::mutex m_mutex;
    std::condition_variable m_cv;
    int32_t m_last_level = -1;
    bool m_received = false;
};

class CabinSenseHalTest : public ::testing::Test {
protected:
    static void SetUpTestSuite() {
        ABinderProcess_setThreadPoolMaxThreadCount(2);
        ABinderProcess_startThreadPool();
    }

    void SetUp() override {
        const std::string instance = std::string(ICabinSense::descriptor) + "/default";
        ::ndk::SpAIBinder binder(AServiceManager_waitForService(instance.c_str()));
        ASSERT_NE(binder.get(), nullptr) << "HAL service not found: " << instance;
        m_hal = ICabinSense::fromBinder(binder);
        ASSERT_NE(m_hal, nullptr);
    }

    std::shared_ptr<ICabinSense> m_hal;
};

TEST_F(CabinSenseHalTest, MonitoringToggleRoundTrip) {
    ASSERT_TRUE(m_hal->setMonitoringEnabled(false).isOk());
    bool enabled = true;
    ASSERT_TRUE(m_hal->isMonitoringEnabled(&enabled).isOk());
    EXPECT_FALSE(enabled);

    ASSERT_TRUE(m_hal->setMonitoringEnabled(true).isOk());
    ASSERT_TRUE(m_hal->isMonitoringEnabled(&enabled).isOk());
    EXPECT_TRUE(enabled);
}

TEST_F(CabinSenseHalTest, RejectsInvalidAlertLevel) {
    EXPECT_FALSE(m_hal->reportAlertLevel(-1).isOk());
    EXPECT_FALSE(m_hal->reportAlertLevel(4).isOk());
}

TEST_F(CabinSenseHalTest, ReceivesOnewayAlertCallback) {
    auto cb = ::ndk::SharedRefBase::make<TestCallback>();
    ASSERT_TRUE(m_hal->setMonitoringEnabled(true).isOk());
    ASSERT_TRUE(m_hal->registerCallback(cb).isOk());

    // Ensure a level transition even if the previous value was already 2.
    ASSERT_TRUE(m_hal->reportAlertLevel(0).isOk());
    ASSERT_TRUE(m_hal->reportAlertLevel(2).isOk());

    EXPECT_TRUE(cb->waitForAlert(2, std::chrono::seconds(2)));

    int32_t current = -1;
    ASSERT_TRUE(m_hal->getAlertLevel(&current).isOk());
    EXPECT_EQ(current, 2);

    ASSERT_TRUE(m_hal->unregisterCallback(cb).isOk());
}

} // namespace

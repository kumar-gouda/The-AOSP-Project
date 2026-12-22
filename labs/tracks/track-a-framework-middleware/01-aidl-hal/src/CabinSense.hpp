#pragma once

#include <aidl/android/hardware/cabinsense/BnCabinSense.h>
#include <aidl/android/hardware/cabinsense/ICabinSenseCallback.h>
#include <android/binder_ibinder.h>

#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace aidl::android::hardware::cabinsense {

class CabinSense : public BnCabinSense {
public:
    CabinSense();
    ~CabinSense() override;

    ::ndk::ScopedAStatus getAlertLevel(int32_t* _aidl_return) override;
    ::ndk::ScopedAStatus setMonitoringEnabled(bool in_enabled) override;
    ::ndk::ScopedAStatus isMonitoringEnabled(bool* _aidl_return) override;
    ::ndk::ScopedAStatus reportAlertLevel(int32_t in_level) override;
    ::ndk::ScopedAStatus registerCallback(
        const std::shared_ptr<ICabinSenseCallback>& in_callback) override;
    ::ndk::ScopedAStatus unregisterCallback(
        const std::shared_ptr<ICabinSenseCallback>& in_callback) override;

    binder_status_t dump(int fd, const char** args, uint32_t numArgs) override;

private:
    struct DeathCookie {
        std::weak_ptr<CabinSense> service;
        AIBinder* binder;
    };

    struct CallbackEntry {
        std::shared_ptr<ICabinSenseCallback> callback;
        DeathCookie* cookie;
    };

    static void onBinderDied(void* cookie);
    static void onDeathCookieUnlinked(void* cookie);
    void removeDeadCallback(const DeathCookie* dead_cookie);

    // Lock order: m_dispatch_mutex -> m_mutex (never reversed).
    std::mutex m_dispatch_mutex;
    mutable std::mutex m_mutex;
    int32_t m_alert_level;
    bool m_monitoring_enabled;
    std::vector<CallbackEntry> m_callbacks;
    AIBinder_DeathRecipient* m_death_recipient;
};

} // namespace aidl::android::hardware::cabinsense

#include "CabinSense.hpp"

#include <android-base/logging.h>

#include <algorithm>
#include <cstdio>

namespace aidl::android::hardware::cabinsense {

namespace {
constexpr int32_t kAlertNone = 0;
constexpr int32_t kAlertCritical = 3;
} // namespace

CabinSense::CabinSense()
    : m_alert_level(kAlertNone),
      m_monitoring_enabled(true),
      m_death_recipient(AIBinder_DeathRecipient_new(&CabinSense::onBinderDied)) {
    if (m_death_recipient != nullptr) {
        AIBinder_DeathRecipient_setOnUnlinked(
            m_death_recipient, &CabinSense::onDeathCookieUnlinked);
    }
}

CabinSense::~CabinSense() {
    if (m_death_recipient != nullptr) {
        // Deleting the recipient automatically unlinks active links and triggers onUnlinked.
        // Note: onUnlinked is not guaranteed to finish executing before delete() returns.
        AIBinder_DeathRecipient_delete(m_death_recipient);
        m_death_recipient = nullptr;
    }
}

::ndk::ScopedAStatus CabinSense::getAlertLevel(int32_t* _aidl_return) {
    if (!_aidl_return) {
        return ::ndk::ScopedAStatus::fromExceptionCode(EX_NULL_POINTER);
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    *_aidl_return = m_alert_level;
    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus CabinSense::setMonitoringEnabled(bool in_enabled) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_monitoring_enabled = in_enabled;
    LOG(INFO) << "CabinSense HAL: monitoring=" << (m_monitoring_enabled ? "ON" : "OFF");
    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus CabinSense::isMonitoringEnabled(bool* _aidl_return) {
    if (!_aidl_return) {
        return ::ndk::ScopedAStatus::fromExceptionCode(EX_NULL_POINTER);
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    *_aidl_return = m_monitoring_enabled;
    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus CabinSense::reportAlertLevel(int32_t in_level) {
    if (in_level < kAlertNone || in_level > kAlertCritical) {
        return ::ndk::ScopedAStatus::fromExceptionCodeWithMessage(
            EX_ILLEGAL_ARGUMENT, "Alert level must be in [0, 3]");
    }

    // Serialize state transition + oneway callback dispatch so concurrent calls
    // cannot deliver stale alert levels out of order. Lock order: m_dispatch_mutex -> m_mutex.
    std::lock_guard<std::mutex> dispatch_lock(m_dispatch_mutex);
    std::vector<std::shared_ptr<ICabinSenseCallback>> snapshot;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_monitoring_enabled) {
            return ::ndk::ScopedAStatus::ok();
        }
        if (m_alert_level == in_level) {
            return ::ndk::ScopedAStatus::ok();
        }
        m_alert_level = in_level;
        snapshot.reserve(m_callbacks.size());
        for (const auto& entry : m_callbacks) {
            snapshot.push_back(entry.callback);
        }
    }

    // Invoke oneway callbacks outside m_mutex so readers/writers are not stalled.
    for (const auto& cb : snapshot) {
        const auto status = cb->onAlertChanged(in_level);
        if (!status.isOk()) {
            LOG(WARNING) << "CabinSense HAL: failed to deliver callback: "
                         << status.getDescription();
        }
    }
    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus CabinSense::registerCallback(
    const std::shared_ptr<ICabinSenseCallback>& in_callback) {
    if (!in_callback) {
        return ::ndk::ScopedAStatus::fromExceptionCode(EX_NULL_POINTER);
    }
    AIBinder* raw_binder = in_callback->asBinder().get();
    if (raw_binder == nullptr || m_death_recipient == nullptr) {
        return ::ndk::ScopedAStatus::fromStatus(STATUS_BAD_VALUE);
    }

    std::lock_guard<std::mutex> lock(m_mutex);
    const auto existing = std::find_if(
        m_callbacks.begin(),
        m_callbacks.end(),
        [raw_binder](const CallbackEntry& entry) {
            return entry.callback->asBinder().get() == raw_binder;
        });
    if (existing != m_callbacks.end()) {
        return ::ndk::ScopedAStatus::ok();
    }

    auto* cookie = new DeathCookie{ref<CabinSense>(), raw_binder};
    const binder_status_t link_status =
        AIBinder_linkToDeath(raw_binder, m_death_recipient, cookie);
    if (link_status != STATUS_OK) {
        // Do NOT delete cookie here: AIBinder_DeathRecipient_setOnUnlinked guarantees
        // onDeathCookieUnlinked(cookie) runs even when linkToDeath returns an error.
        return ::ndk::ScopedAStatus::fromStatus(link_status);
    }

    m_callbacks.push_back(CallbackEntry{in_callback, cookie});
    LOG(INFO) << "CabinSense HAL: callback registered (count=" << m_callbacks.size() << ")";
    return ::ndk::ScopedAStatus::ok();
}

::ndk::ScopedAStatus CabinSense::unregisterCallback(
    const std::shared_ptr<ICabinSenseCallback>& in_callback) {
    if (!in_callback) {
        return ::ndk::ScopedAStatus::fromExceptionCode(EX_NULL_POINTER);
    }
    AIBinder* raw_binder = in_callback->asBinder().get();
    std::shared_ptr<ICabinSenseCallback> callback_to_unlink;
    DeathCookie* cookie_to_unlink = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        const auto it = std::find_if(
            m_callbacks.begin(),
            m_callbacks.end(),
            [raw_binder](const CallbackEntry& entry) {
                return entry.callback->asBinder().get() == raw_binder;
            });
        if (it == m_callbacks.end()) {
            return ::ndk::ScopedAStatus::ok();
        }
        callback_to_unlink = std::move(it->callback);
        cookie_to_unlink = it->cookie;
        m_callbacks.erase(it);
    }

    // Keep callback_to_unlink alive so raw_binder stays valid through unlinkToDeath().
    // Note: if onBinderDied races and unlinks first, onDeathCookieUnlinked deletes cookie_to_unlink;
    // holding m_mutex through unlinkToDeath is avoided to prevent re-entrant lock inversion.
    if (cookie_to_unlink != nullptr && m_death_recipient != nullptr) {
        const binder_status_t unlink_status =
            AIBinder_unlinkToDeath(raw_binder, m_death_recipient, cookie_to_unlink);
        if (unlink_status != STATUS_OK) {
            LOG(WARNING) << "CabinSense HAL: unlinkToDeath returned status=" << unlink_status;
        }
    }
    return ::ndk::ScopedAStatus::ok();
}

binder_status_t CabinSense::dump(int fd, const char** /*args*/, uint32_t /*numArgs*/) {
    int32_t level = 0;
    bool enabled = false;
    std::size_t cb_count = 0;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        level = m_alert_level;
        enabled = m_monitoring_enabled;
        cb_count = m_callbacks.size();
    }
    dprintf(fd, "CabinSense AIDL HAL\n");
    dprintf(fd, "  monitoring_enabled: %s\n", enabled ? "true" : "false");
    dprintf(fd, "  alert_level:        %d\n", level);
    dprintf(fd, "  active_callbacks:   %zu\n", cb_count);
    return STATUS_OK;
}

void CabinSense::onBinderDied(void* cookie) {
    auto* death_cookie = static_cast<DeathCookie*>(cookie);
    if (death_cookie == nullptr) {
        return;
    }
    if (const auto service = death_cookie->service.lock()) {
        service->removeDeadCallback(death_cookie);
    }
}

void CabinSense::onDeathCookieUnlinked(void* cookie) {
    delete static_cast<DeathCookie*>(cookie);
}

void CabinSense::removeDeadCallback(const DeathCookie* dead_cookie) {
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto before = m_callbacks.size();
    m_callbacks.erase(
        std::remove_if(
            m_callbacks.begin(),
            m_callbacks.end(),
            [dead_cookie](const CallbackEntry& entry) {
                return entry.cookie == dead_cookie;
            }),
        m_callbacks.end());
    if (m_callbacks.size() != before) {
        LOG(INFO) << "CabinSense HAL: pruned dead client callback (remaining="
                  << m_callbacks.size() << ")";
    }
}

} // namespace aidl::android::hardware::cabinsense

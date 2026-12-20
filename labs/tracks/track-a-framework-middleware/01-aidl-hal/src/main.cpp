#include "CabinSense.hpp"

#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <android-base/logging.h>

#include <cstdlib>
#include <string>

using aidl::android::hardware::cabinsense::CabinSense;

int main(int /*argc*/, char** argv) {
    android::base::InitLogging(argv, android::base::LogdLogger(android::base::MAIN));

    // Allow concurrent Binder transactions and async death notifications.
    ABinderProcess_setThreadPoolMaxThreadCount(4);
    ABinderProcess_startThreadPool();

    const std::shared_ptr<CabinSense> service = ndk::SharedRefBase::make<CabinSense>();
    const std::string instance = std::string(CabinSense::descriptor) + "/default";

    const binder_status_t status =
        AServiceManager_addService(service->asBinder().get(), instance.c_str());
    CHECK_EQ(status, STATUS_OK);

    LOG(INFO) << "CabinSense AIDL HAL started: " << instance;
    ABinderProcess_joinThreadPool();

    return EXIT_FAILURE; // Should not reach here
}

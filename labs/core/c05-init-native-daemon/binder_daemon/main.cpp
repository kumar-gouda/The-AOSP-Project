#include <android/binder_process.h>
#include <android-base/logging.h>

int main(int /*argc*/, char** argv) {
    android::base::InitLogging(argv, android::base::LogdLogger(android::base::MAIN));

    LOG(INFO) << "Starting native libbinder_ndk daemon...";

    // Size the thread pool explicitly for concurrent incoming Binder transactions
    // and asynchronous callbacks / death-recipient notifications.
    ABinderProcess_setThreadPoolMaxThreadCount(4);
    ABinderProcess_startThreadPool();

    LOG(INFO) << "NDK Binder thread pool ready. Joining thread pool.";
    ABinderProcess_joinThreadPool();

    return 0;
}

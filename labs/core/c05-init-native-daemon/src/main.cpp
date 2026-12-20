#include <android-base/logging.h>
#include <csignal>
#include <unistd.h>

namespace {

volatile sig_atomic_t g_running = 1;

void signal_handler(int /*signum*/) {
    // Only async-signal-safe operations are allowed inside a signal handler.
    g_running = 0;
}

bool install_signal_handlers() {
    struct sigaction sa {};
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    return sigaction(SIGTERM, &sa, nullptr) == 0 &&
           sigaction(SIGINT, &sa, nullptr) == 0;
}

} // namespace

int main(int /*argc*/, char** argv) {
    android::base::InitLogging(argv, android::base::LogdLogger(android::base::MAIN));

    if (!install_signal_handlers()) {
        LOG(ERROR) << "my_daemon: failed to install signal handlers";
        return 1;
    }

    LOG(INFO) << "my_daemon started (PID=" << getpid() << ")";

    while (g_running) {
        // Periodic background work placeholder (interruptible by SIGTERM/SIGINT).
        sleep(2);
    }

    LOG(INFO) << "my_daemon shutting down cleanly on signal.";
    return 0;
}

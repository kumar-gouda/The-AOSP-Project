/**
 * @file deadlock_target.cpp
 * @brief Deterministic AB/BA lock-order inversion deadlock.
 *
 * A barrier ensures Thread 1 holds mutex_a while Thread 2 holds mutex_b
 * before each requests the other's mutex.
 */

#include <condition_variable>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

namespace {

void trigger_deadlock() {
    std::mutex mutex_a;
    std::mutex mutex_b;
    std::mutex barrier_mtx;
    std::condition_variable barrier_cv;
    int arrived = 0;

    auto wait_at_barrier = [&]() {
        std::unique_lock<std::mutex> lock(barrier_mtx);
        ++arrived;
        if (arrived == 2) {
            barrier_cv.notify_all();
        } else {
            barrier_cv.wait(lock, [&]() { return arrived == 2; });
        }
    };

    std::thread t1([&]() {
        std::lock_guard<std::mutex> lock_a(mutex_a);
        std::cout << "[T1] Acquired mutex_a, waiting for T2...\n";
        wait_at_barrier();
        std::cout << "[T1] Requesting mutex_b (will deadlock)...\n";
        std::lock_guard<std::mutex> lock_b(mutex_b);
        std::cout << "[T1] Acquired both locks.\n";
    });

    std::thread t2([&]() {
        std::lock_guard<std::mutex> lock_b(mutex_b);
        std::cout << "[T2] Acquired mutex_b, waiting for T1...\n";
        wait_at_barrier();
        std::cout << "[T2] Requesting mutex_a (will deadlock)...\n";
        std::lock_guard<std::mutex> lock_a(mutex_a);
        std::cout << "[T2] Acquired both locks.\n";
    });

    t1.join();
    t2.join();
}

} // namespace

int main(int argc, char** argv) {
    std::cout << "=== Core c07: Deterministic AB/BA Deadlock Target ===\n";
    if (argc > 1 && std::string(argv[1]) == "--trigger") {
        trigger_deadlock();
    } else {
        std::cout << "Run with '--trigger' to reproduce AB/BA deadlock (use timeout 2s).\n";
    }
    return 0;
}

#include <condition_variable>
#include <cstdint>
#include <iostream>
#include <mutex>
#include <thread>

int main() {
    std::mutex mtx;
    std::condition_variable cv;
    bool ready = false;
    std::int32_t alert_level = 0;
    std::int32_t observed = -1;

    // Consumer sleeps without busy-waiting until predicate becomes true.
    std::thread consumer([&]() {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [&]() { return ready; });
        observed = alert_level;
    });

    // Producer updates shared state under lock_guard, then notifies outside lock.
    {
        std::lock_guard<std::mutex> lock(mtx);
        alert_level = 3;
        ready = true;
    }
    cv.notify_one();

    consumer.join();

    if (observed != 3) {
        return 1;
    }

    std::cout << "OK: 04_mutex_and_cv (observed=" << observed << ")\n";
    return 0;
}

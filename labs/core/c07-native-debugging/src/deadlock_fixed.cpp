/**
 * @file deadlock_fixed.cpp
 * @brief Fix for deadlock_target.cpp using std::scoped_lock.
 */

#include <iostream>
#include <mutex>
#include <thread>

int main() {
    std::mutex mutex_a;
    std::mutex mutex_b;
    int shared_value = 0;

    std::thread t1([&]() {
        for (int i = 0; i < 100; ++i) {
            std::scoped_lock lock(mutex_a, mutex_b);
            ++shared_value;
        }
    });

    std::thread t2([&]() {
        for (int i = 0; i < 100; ++i) {
            // Order of arguments no longer matters: std::scoped_lock avoids deadlock.
            std::scoped_lock lock(mutex_b, mutex_a);
            ++shared_value;
        }
    });

    t1.join();
    t2.join();
    std::cout << "Completed safely with shared_value=" << shared_value << '\n';
    return shared_value == 200 ? 0 : 1;
}

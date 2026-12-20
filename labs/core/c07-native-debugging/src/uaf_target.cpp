/**
 * @file uaf_target.cpp
 * @brief Deterministic Use-After-Free (heap-use-after-free under ASan).
 *
 * Unlike sleep-based demos, a condition_variable guarantees the worker deletes
 * the object BEFORE main dereferences it — reproducible on every run.
 */

#include <condition_variable>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

namespace {

struct SensorListener {
    int id;
    std::string name;

    void onData(int value) const {
        std::cout << "Listener [" << name << " #" << id
                  << "] received sensor data: " << value << '\n';
    }
};

void trigger_uaf() {
    SensorListener* listener = new SensorListener{101, "CabinTempSensor"};
    std::mutex mtx;
    std::condition_variable cv;
    bool deleted = false;

    std::thread worker([&]() {
        std::cout << "[Worker] Deleting listener while main still holds raw pointer...\n";
        delete listener;
        {
            std::lock_guard<std::mutex> lock(mtx);
            deleted = true;
        }
        cv.notify_one();
    });

    {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [&]() { return deleted; });
    }

    std::cout << "[Main] Calling onData() on freed pointer (ASan will abort)...\n";
    listener->onData(980); // Intentional heap-use-after-free

    worker.join();
}

} // namespace

int main(int argc, char** argv) {
    std::cout << "=== Core c07: Deterministic Use-After-Free Target ===\n";
    std::cout << "Compile: g++ -std=c++17 -pthread -O1 -g -fsanitize=address,undefined "
                 "-fno-omit-frame-pointer src/uaf_target.cpp -o uaf_target\n";
    if (argc > 1 && std::string(argv[1]) == "--trigger") {
        trigger_uaf();
    } else {
        std::cout << "Run with '--trigger' to reproduce heap-use-after-free.\n";
    }
    return 0;
}

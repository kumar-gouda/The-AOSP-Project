/**
 * @file uaf_fixed.cpp
 * @brief Fix for uaf_target.cpp using std::shared_ptr + std::weak_ptr.
 */

#include <condition_variable>
#include <iostream>
#include <memory>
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

} // namespace

int main() {
    auto listener = std::make_shared<SensorListener>(SensorListener{101, "CabinTempSensor"});
    const std::weak_ptr<SensorListener> weak_listener = listener;

    std::mutex mtx;
    std::condition_variable cv;
    bool owner_released = false;

    std::thread worker([&]() {
        listener.reset();
        {
            std::lock_guard<std::mutex> lock(mtx);
            owner_released = true;
        }
        cv.notify_one();
    });

    {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [&]() { return owner_released; });
    }

    if (const auto locked = weak_listener.lock()) {
        locked->onData(980);
    } else {
        std::cout << "[Main] Listener already expired — skipping callback safely.\n";
    }

    worker.join();
    return 0;
}

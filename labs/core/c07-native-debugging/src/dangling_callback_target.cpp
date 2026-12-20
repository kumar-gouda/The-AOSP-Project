/**
 * @file dangling_callback_target.cpp
 * @brief Deterministic dangling `this` callback crash in CabinSense client.
 */

#include <condition_variable>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

namespace {

class TelemetryClient {
public:
    explicit TelemetryClient(std::string name) : m_name(std::move(name)) {}

    std::function<void(int)> makeUnsafeCallback() {
        // BUG: captures raw `this` with no lifetime guarantee.
        return [this](int alert_level) {
            std::cout << "[Callback] " << m_name
                      << " received alert level " << alert_level << '\n';
        };
    }

private:
    std::string m_name;
};

void trigger_dangling_callback() {
    std::function<void(int)> cb;
    {
        auto client = std::make_unique<TelemetryClient>("CabinSenseClusterUI");
        cb = client->makeUnsafeCallback();
        std::cout << "[Main] Destroying TelemetryClient while callback is still pending...\n";
    }

    std::mutex mtx;
    std::condition_variable cv;
    bool dispatched = false;

    std::thread worker([&]() {
        std::cout << "[Worker] Invoking callback with dangling `this` (ASan will abort)...\n";
        cb(3); // Intentional heap-use-after-free
        {
            std::lock_guard<std::mutex> lock(mtx);
            dispatched = true;
        }
        cv.notify_one();
    });

    {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [&]() { return dispatched; });
    }
    worker.join();
}

} // namespace

int main(int argc, char** argv) {
    std::cout << "=== Core c07: Deterministic Dangling Callback Target ===\n";
    if (argc > 1 && std::string(argv[1]) == "--trigger") {
        trigger_dangling_callback();
    } else {
        std::cout << "Run with '--trigger' to reproduce dangling `this` callback UAF.\n";
    }
    return 0;
}

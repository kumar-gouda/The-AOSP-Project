/**
 * @file dangling_callback_fixed.cpp
 * @brief Fix for dangling_callback_target.cpp using enable_shared_from_this + weak_ptr.
 */

#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

namespace {

class TelemetryClient final : public std::enable_shared_from_this<TelemetryClient> {
public:
    explicit TelemetryClient(std::string name) : m_name(std::move(name)) {}

    std::function<void(int)> makeSafeCallback() {
        std::weak_ptr<TelemetryClient> weak_self = shared_from_this();
        return [weak_self](int alert_level) {
            if (const auto self = weak_self.lock()) {
                std::cout << "[Callback] " << self->m_name
                          << " received alert level " << alert_level << '\n';
            } else {
                std::cout << "[Callback] Client destroyed — ignoring alert "
                          << alert_level << " safely.\n";
            }
        };
    }

private:
    std::string m_name;
};

} // namespace

int main() {
    std::function<void(int)> cb;
    {
        auto client = std::make_shared<TelemetryClient>("CabinSenseClusterUI");
        cb = client->makeSafeCallback();
        cb(1); // Live invocation
    }

    // Safe invocation after client destruction on another thread
    std::thread worker([&]() { cb(3); });
    worker.join();
    return 0;
}

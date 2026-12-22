#include <iostream>
#include <memory>
#include <utility>

namespace {

int g_alive = 0;

struct Node {
    // weak_ptr prevents a shared_ptr reference cycle (memory leak under LeakSanitizer/ASan).
    std::weak_ptr<Node> peer;

    Node() { ++g_alive; }
    ~Node() { --g_alive; }
};

struct Payload {
    int value;
    explicit Payload(int v) : value(v) {}
};

} // namespace

int main() {
    // 1. unique_ptr: exclusive ownership, transfer via std::move.
    auto owner_a = std::make_unique<Payload>(42);
    auto owner_b = std::move(owner_a);
    if (owner_a != nullptr || owner_b == nullptr || owner_b->value != 42) {
        return 1;
    }

    // 2. shared_ptr + weak_ptr: break circular references cleanly.
    {
        auto n1 = std::make_shared<Node>();
        auto n2 = std::make_shared<Node>();
        n1->peer = n2;
        n2->peer = n1;
        if (g_alive != 2 || n1.use_count() != 1 || n2.use_count() != 1) {
            return 2;
        }
        // Always lock() a weak_ptr before accessing the observed object.
        if (auto locked = n1->peer.lock(); !locked) {
            return 3;
        }
    }

    if (g_alive != 0) {
        return 4; // Would be non-zero if peer were a shared_ptr cycle
    }

    std::cout << "OK: 03_smart_pointers (alive=" << g_alive << ")\n";
    return 0;
}

#include <iostream>
#include <string>
#include <utility>

namespace {

int g_destroyed_count = 0;

// RAII wrapper: acquires a named resource in constructor, releases in destructor.
class ScopedSensorGuard {
public:
    explicit ScopedSensorGuard(std::string name) : m_name(std::move(name)) {
        std::cout << "[acquire] " << m_name << '\n';
    }

    ~ScopedSensorGuard() {
        ++g_destroyed_count;
        std::cout << "[release] " << m_name << '\n';
    }

    ScopedSensorGuard(const ScopedSensorGuard&) = delete;
    ScopedSensorGuard& operator=(const ScopedSensorGuard&) = delete;

private:
    std::string m_name;
};

} // namespace

int main() {
    {
        // Stack lifetime: destructor runs automatically at the closing '}'.
        ScopedSensorGuard outer("outer_fd");
        {
            ScopedSensorGuard inner("inner_lock");
            if (g_destroyed_count != 0) {
                return 1;
            }
        }
        // inner is already released here (LIFO order).
        if (g_destroyed_count != 1) {
            return 2;
        }
    }
    // outer is now released too — zero manual free() / close() calls.
    if (g_destroyed_count != 2) {
        return 3;
    }
    std::cout << "OK: 01_stack_heap_raii (destroyed=" << g_destroyed_count << ")\n";
    return 0;
}

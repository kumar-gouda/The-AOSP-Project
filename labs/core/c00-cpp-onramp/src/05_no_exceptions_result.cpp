#include <cstdint>
#include <iostream>
#include <optional>

namespace {

enum class Status : std::int32_t {
    kOk = 0,
    kOutOfRange = 1,
};

struct AlertResult {
    Status status;
    std::optional<std::int32_t> level;
};

// Mirrors AOSP HAL code compiled with -fno-exceptions: return status instead of throw.
AlertResult validateAlertLevel(std::int32_t raw_level) noexcept {
    if (raw_level < 0 || raw_level > 3) {
        return {Status::kOutOfRange, std::nullopt};
    }
    return {Status::kOk, raw_level};
}

} // namespace

int main() {
    const AlertResult bad = validateAlertLevel(7);
    if (bad.status != Status::kOutOfRange || bad.level.has_value()) {
        return 1;
    }

    const AlertResult good = validateAlertLevel(2);
    if (good.status != Status::kOk || !good.level.has_value() || *good.level != 2) {
        return 2;
    }

    std::cout << "OK: 05_no_exceptions_result (level=" << *good.level << ")\n";
    return 0;
}

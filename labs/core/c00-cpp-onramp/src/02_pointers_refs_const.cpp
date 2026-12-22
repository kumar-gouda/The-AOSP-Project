#include <cstdint>
#include <iostream>
#include <vector>

namespace {

// Read-only input passed by const reference: zero copy, cannot mutate caller data.
std::int32_t maxReading(const std::vector<std::int32_t>& readings) noexcept {
    if (readings.empty()) {
        return 0;
    }
    std::int32_t best = readings[0];
    for (std::int32_t r : readings) {
        if (r > best) {
            best = r;
        }
    }
    return best;
}

// AOSP AIDL/NDK style out-pointer: caller owns storage, function checks nullptr.
bool tryComputeMax(const std::vector<std::int32_t>& readings, std::int32_t* out_max) noexcept {
    if (out_max == nullptr || readings.empty()) {
        return false;
    }
    *out_max = maxReading(readings);
    return true;
}

} // namespace

int main() {
    const std::vector<std::int32_t> temps = {22, 31, 46, 29};

    if (tryComputeMax(temps, nullptr)) {
        return 1; // Must reject null out-pointer cleanly
    }

    const std::vector<std::int32_t> empty;
    std::int32_t out = -1;
    if (tryComputeMax(empty, &out)) {
        return 2; // Must reject empty input
    }

    if (!tryComputeMax(temps, &out) || out != 46) {
        return 3;
    }

    std::cout << "OK: 02_pointers_refs_const (max=" << out << ")\n";
    return 0;
}

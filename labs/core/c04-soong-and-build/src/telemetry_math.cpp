#include "telemetry_math.hpp"

namespace aosp::soong_lab {

std::int64_t sumSamples(const std::vector<std::int32_t>& samples) noexcept {
    std::int64_t total = 0;
    for (std::int32_t value : samples) {
        total += value;
    }
    return total;
}

} // namespace aosp::soong_lab

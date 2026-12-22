#pragma once

#include <cstdint>
#include <vector>

namespace aosp::soong_lab {

/**
 * @brief Computes integer sum over a small telemetry sample slice.
 *
 * Uses int64_t accumulation to avoid signed 32-bit overflow under UBSan.
 */
std::int64_t sumSamples(const std::vector<std::int32_t>& samples) noexcept;

} // namespace aosp::soong_lab

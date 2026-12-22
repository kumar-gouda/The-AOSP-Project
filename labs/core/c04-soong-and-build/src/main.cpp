#include "telemetry_math.hpp"

#include <android-base/logging.h>

#include <cstdint>
#include <iostream>
#include <vector>

int main(int /*argc*/, char** argv) {
    android::base::InitLogging(argv, android::base::LogdLogger(android::base::MAIN));
    LOG(INFO) << "Phase 2 Instrumentation: ASan/UBSan build active";

    const std::vector<std::int32_t> numbers = {1, 2, 3, 4, 5};
    const std::int64_t sum = aosp::soong_lab::sumSamples(numbers);

    std::cout << "Computed sum: " << sum << std::endl;
    return 0;
}

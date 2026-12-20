#include <iostream>
#include <unistd.h>

#if defined(__has_feature)
#if __has_feature(cfi)
#define CABINSENSE_HAS_CLANG_CFI 1
#endif
#endif

int main() {
    std::cout << "=== Track E Hardening: Compile-Time Mitigation Report ===\n";

#if defined(__SSP_STRONG__)
    std::cout << "1. Stack Protector: STRONG (-fstack-protector-strong) DETECTED\n";
#elif defined(__SSP__)
    std::cout << "1. Stack Protector: BASIC (-fstack-protector) DETECTED\n";
#else
    std::cout << "1. Stack Protector: NOT DETECTED\n";
#endif

#if defined(_FORTIFY_SOURCE) && _FORTIFY_SOURCE > 0
    std::cout << "2. Fortify Source: Level " << _FORTIFY_SOURCE << " DETECTED\n";
#else
    std::cout << "2. Fortify Source: NOT DETECTED\n";
#endif

#ifdef CABINSENSE_HAS_CLANG_CFI
    std::cout << "3. Clang Forward-Edge CFI: ENABLED\n";
#else
    std::cout << "3. Clang Forward-Edge CFI: NOT ENABLED (requires Clang + sanitize.cfi)\n";
#endif

    std::cout << "Process PID: " << getpid() << '\n';
    return 0;
}

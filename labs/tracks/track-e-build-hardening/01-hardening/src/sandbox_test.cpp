#include <iostream>
#include <unistd.h>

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

// Clang does NOT define __has_feature(cfi) (verified false on Clang 18 even with -fsanitize=cfi).
// Check CFI on the linked ELF binary instead: llvm-nm <bin> | grep -E '__cfi_check|\.cfi'
#if defined(CABINSENSE_CFI_CONFIGURED) && CABINSENSE_CFI_CONFIGURED
    std::cout << "3. Clang Forward-Edge CFI: CONFIGURED via build flag (verify ELF with: llvm-nm <bin> | grep __cfi_check)\n";
#else
    std::cout << "3. Clang Forward-Edge CFI: NOT CONFIGURED (compile with Soong sanitize.cfi: true; verify ELF with llvm-nm)\n";
#endif

    std::cout << "Process PID: " << getpid() << '\n';
    return 0;
}

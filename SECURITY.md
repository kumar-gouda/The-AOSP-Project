# Security Policy

## Scope

This repository contains:
- A static documentation site (`aosp-mastery-site/`) built with Docusaurus (no server backend, no authentication, no remote telemetry; learner progress is stored locally in `localStorage`).
- Educational lab code (`labs/`) illustrating C++17, Binder/AIDL HAL, SELinux policy, AAOS CarService/HMI, and Linux kernel module concepts.

Lab code is **educational reference material** and is not certified for production automotive safety or security deployment without full AOSP build, SELinux `neverallow`, CTS/VTS, fuzzing, and hardware review.

## Reporting a Vulnerability

If you discover a security issue in:
- The web platform (e.g., XSS in interactive components, unsafe JSON import handling, supply-chain dependency vulnerabilities), or
- Educational examples that teach an unsafe pattern (e.g., use-after-free, double-free, privilege escalation myth, missing permission check before `clearCallingIdentity()`),

please report it privately by opening a **GitHub Security Advisory** via the repository's **Security** tab (`https://github.com/kumar-gouda/The-AOSP-Project/security/advisories/new`).

If you cannot use GitHub Security Advisories, open a minimal issue **without** exploit payloads or secrets and ask a maintainer how to share details privately.

## What to Include

- Affected file path(s) and line number(s)
- Commit SHA or branch
- Expected vs. actual behavior (or minimal reproduction steps)
- Suggested fix or upstream reference, if available

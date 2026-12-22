# 🤖 The AOSP Project — AOSP Mastery

[![CI](https://github.com/kumar-gouda/The-AOSP-Project/actions/workflows/ci.yml/badge.svg)](https://github.com/kumar-gouda/The-AOSP-Project/actions/workflows/ci.yml)
[![GitHub Pages](https://img.shields.io/badge/Live%20Platform-GitHub%20Pages-2ea44f?style=flat-square&logo=github)](https://kumar-gouda.github.io/The-AOSP-Project/)
[![AOSP Target](https://img.shields.io/badge/AOSP%20Target-Android%2017%20%2F%20API%2037-3DDC84?style=flat-square&logo=android)](https://source.android.com)
[![Kernel Baseline](https://img.shields.io/badge/Kernel-ACK%206.18%20GKI-blue?style=flat-square&logo=linux)](https://source.android.com/docs/core/architecture/kernel)
[![Node.js Version](https://img.shields.io/badge/Node.js-%3E%3D20.0.0-green?style=flat-square&logo=node.js)](https://nodejs.org)
[![License](https://img.shields.io/badge/License-Apache%202.0-lightgrey?style=flat-square)](LICENSE)

> **A project-based curriculum, interactive learning platform, and hands-on companion workspace: from C++17 and systems fundamentals to production-grade AOSP, Linux kernel, and real-device bring-up.**

🌐 **Live Platform:** [https://kumar-gouda.github.io/The-AOSP-Project/](https://kumar-gouda.github.io/The-AOSP-Project/)  
💻 **Companion Workspace:** [`labs/`](./labs/)

---

## 🌟 Overview

**AOSP Mastery** is a local-first learning platform and curriculum (built with Node.js, Docusaurus, and React — no backend or remote APIs required at runtime) designed for software engineers who know standard high-level programming (Java, Kotlin, Python, basic C++) but have little or no background in Linux systems programming, the Linux kernel, or Android platform internals.

Instead of forcing every engineer through one linear 18-phase manual, the platform uses a **Hub-and-Spoke** architecture (**Core → Branch by Track**) unified around one living AAOS subsystem—**`CabinSense` (Cabin Telemetry & Driver Alert System)** (19 curriculum units: 18 core spine phases + Track B HMI lesson):

```text
  +-------------------------------------------------------------------------+
  | Track B HMI: CabinSenseActivity (distractionOptimized) + RRO + UI       |
  |              (aosp_cf_x86_64_auto)                                      |
  +------------------------------------+------------------------------------+
                                       | CarPropertyManager (0x21400101)
  +------------------------------------v------------------------------------+
  | AAOS VHAL: FakeVehicleHardware (property transport layer)               |
  +------------------------------------+------------------------------------+
                                       | VHAL <-> CarService sync
  +------------------------------------v------------------------------------+
  | Track A Framework: CabinSenseService inside CarService (carservice_app) |
  |   - Connects to ICabinSense/default with linkToDeath + backoff retry    |
  |   - Forwards HAL alerts -> VHAL (echo-loop guard + rollback on failure) |
  |   - Standalone JNI lab (libcabinsense_jni) wraps host C++17 engine      |
  +------------------------------------+------------------------------------+
                                       | @VintfStability AIDL (libbinder_ndk)
  +------------------------------------v------------------------------------+
  | Track A Native: ICabinSense/default HAL (death cookies, dump, callbacks)|
  +------------------------------------+------------------------------------+
                                       | Treble SELinux (Core c06)
  +------------------------------------v------------------------------------+
  | Core c06 Policy: public/hal_cabinsense.te + private/carservice_app.te   |
  |                  + vendor_hal/hal_cabinsense_default.te                 |
  +------------------------------------+------------------------------------+
                                       | Optional Track C
  +------------------------------------v------------------------------------+
  | Track C BSP/Kernel: GKI/KMI, kmod, platform driver (kernel guard), GBL  |
  +-------------------------------------------------------------------------+
```

---

## 🗺️ The 19-Unit Curriculum (18 Spine Phases + Track B)

| Phase | Title | Tier | Est. Time | Focus & Deliverable |
| :---: | :--- | :---: | :---: | :--- |
| **−1** | **[Foundation](aosp-mastery-site/docs/phase-minus-1-foundation.mdx)** | Builder | ~6 hrs | C++17 memory models, RAII, `std::move`, `sp<>`/`wp<>`, `container_of`, `ERR_PTR`, ELF anatomy |
| **0** | **[Basecamp](aosp-mastery-site/docs/phase-0-basecamp.mdx)** | Recruit | ~3 hrs | Hardware self-checks (400GB disk, 64GB RAM), `repo`, Cuttlefish KVM setup, tree navigation |
| **1** | **[Systems Foundations](aosp-mastery-site/docs/phase-1-systems.mdx)** | Builder | ~5 hrs | Virtual memory, page tables, `fork()` Copy-On-Write, `mmap`, ARM64 cross-compile, `strace` |
| **2** | **[Build System](aosp-mastery-site/docs/phase-2-build-system.mdx)** | Builder | ~8 hrs | Soong (`Android.bp`), Kati (`Android.mk`), Ninja graphs, `lunch` targets, `userdebug` vs `user` |
| **3** | **[Boot & Init](aosp-mastery-site/docs/phase-3-boot-init.mdx)** | Builder | ~4 hrs | 6-stage boot chain, `init` (PID 1), `init.rc` services/actions, `dmesg` vs `logcat`, system properties |
| **4** | **[Kernel Foundations](aosp-mastery-site/docs/phase-4-kernel-foundations.mdx)** | Engineer | ~6 hrs | ACK, GKI, KMI (STG/`gendwarfksyms`), Kleaf Bazel builds, Binder `mmap` (`1016 KB` on 4 KB pages) |
| **5** | **[Native Runtime](aosp-mastery-site/docs/phase-5-native-runtime.mdx)** | Engineer | ~5 hrs | Bionic libc vs glibc, NDK native daemon, Zygote COW app fork, `dex2oat` AOT/JIT, Rust in AOSP |
| **6** | **[HAL, Treble & Binder](aosp-mastery-site/docs/phase-6-hal-binder.mdx)** | Engineer | ~6 hrs | Treble partition split, AIDL HAL, Proxy (`Bp`) vs Stub (`Bn`), `libbinder_ndk`, VINTF, VTS tests |
| **7** | **[Framework Layer](aosp-mastery-site/docs/phase-7-framework-layer.mdx)** | Engineer | ~5 hrs | `system_server` lifecycle, `SystemService`, `clearCallingIdentity()`, Manager pattern, `atest` |
| **8** | **[Security Model](aosp-mastery-site/docs/phase-8-security-model.mdx)** | Engineer | ~5 hrs | DAC vs MAC, SELinux domains, resolving real AVC denials, compile-time `neverallow`, AVB 2.0 |
| **9** | **[Debugging & Performance](aosp-mastery-site/docs/phase-9-debugging-performance.mdx)** | Engineer | ~4 hrs | Native crash `tombstones`, `ndk-stack` symbolication, Perfetto SQL trace querying, `ftrace` |
| **10** | **[Kernel Mastery](aosp-mastery-site/docs/phase-10-kernel-mastery.mdx)** | Architect | ~6 hrs | Out-of-tree `.ko` modules, `/proc` vs `/sys` vs `/dev`, `seq_file`, decoding ARM64 Oops, KUnit |
| **10.5** | **[Subsystems & Drivers](aosp-mastery-site/docs/phase-10-5-drivers.mdx)** | Architect | ~8 hrs | Linux Driver Model (Bus/Device/Driver), Device Tree (`.dts`), `probe()`, `fops`, `copy_to_user`, IIO |
| **11** | **[Real Device Fundamentals](aosp-mastery-site/docs/phase-11-real-device.mdx)** | Architect | ~3 hrs | Cuttlefish vs Pixel, physical partitions vs `super.img`, `fastbootd`, A/B update state machine |
| **12** | **[Pixel Bring-Up Workshop](aosp-mastery-site/docs/phase-12-pixel-bringup.mdx)** | Master | ~10 hrs | `BoardConfig.mk`, extracting vendor blobs, compiling hardware targets, flashing, brick prevention |
| **13** | **[Production Readiness](aosp-mastery-site/docs/phase-13-production-readiness.mdx)** | Architect | ~6 hrs | Memory-safe Rust daemons, modular APEX containers, Gralloc/HWC graphics pipeline, Tradefed |
| **14** | **[Contribution Workflow](aosp-mastery-site/docs/phase-14-contribution.mdx)** | Architect | ~3 hrs | Google Gerrit review workflow, `repo upload`, `Change-Id` hooks, AOSP commit standards |
| **15** | **[Capstone Project](aosp-mastery-site/docs/phase-15-capstone.mdx)** | Architect | ~20 hrs | End-to-end full-stack vertical slice, defined CTS/VTS acceptance test subset, signed public fork |
| **Track B** | **[AAOS HMI & SystemUI](aosp-mastery-site/docs/track-b-hmi-systemui.mdx)** | Engineer | ~4 hrs | `CarPropertyManager`, `distractionOptimized`, RRO overlays, scalable HMI on AAOS |

---

## 💻 Companion Workspace (`labs/`)

Alongside the interactive curriculum site, this repository includes the Hub-and-Spoke engineering companion workspace in [`labs/`](./labs/):

```text
labs/
├── core/                                    <-- Mandatory Core (c00–c07)
│   ├── c00-cpp-onramp/                      <-- Beginner C++17 on-ramp (RAII, smart ptrs, mutex, Result)
│   ├── c01-env-and-cuttlefish/              <-- Environment verification gate
│   ├── c02-cpp17-core/                      <-- C++17 RingBuffer (RAII, Move Semantics, GTest)
│   ├── c03-ipc-and-binder/                  <-- POSIX Shared Memory Producer & Consumer
│   ├── c04-soong-and-build/                 <-- Soong cc_defaults, shared lib, visibility, vendor variant, sanitizers
│   ├── c05-init-native-daemon/              <-- Android init .rc + native C++ Binder daemon
│   ├── c06-selinux-essentials/              <-- Treble SELinux split (public/, private/, vendor_hal/) & service_contexts
│   └── c07-native-debugging/                <-- Reproducible Use-After-Free diagnostics sandbox
├── tracks/                                  <-- Specializations (pick one after Core)
│   ├── track-a-framework-middleware/        <-- CabinSense: AIDL HAL + standalone JNI lab + VHAL + CarService
│   ├── track-b-hmi-systemui/                <-- AAOS HMI + RRO + Scalable UI
│   ├── track-c-bsp-kernel/                  <-- ABI probe, GKI/KMI, kmod, driver, image analysis, board bring-up
│   ├── track-d-multimedia-audio/            <-- Planned / Roadmap: AudioFlinger, CarAudioService, Mock EVS
│   └── track-e-build-hardening/             <-- Compile hardening & Gerrit Change-Id hooks
├── electives/                               <-- Optional modules (Rust in AOSP, SDV Core notes)
└── verify.sh                                <-- Automated verification suite
```

### Verification Scope (CI-Verified vs. AOSP Tree Modules)

| Tier | What Is Covered | How It Is Verified |
| :--- | :--- | :--- |
| **Host-CI Verified** (`STATIC-CHECKED` / `HOST-TESTED`) | `aosp-mastery-site/` (19 core units, 3 Stage 0 guides, 11 visual micro-lessons, 7 technical SVGs, native Mermaid diagrams, 23 competencies, 60 glossary terms, strict links, Node unit tests), `labs/core/c00-cpp-onramp`, `labs/core/c02-cpp17-core`, `labs/core/c07-native-debugging`, `labs/tracks/track-a-framework-middleware/host-core`, `01-abi-probe`, `gki_abi_checker.py`, `labs/**/*.sh` (`bash -n` + `shellcheck`), XML/JSON/Soong `..`/SELinux contract checks | Automatically on every PR & push via GitHub Actions (`CMake + GTest + ASan/UBSan + TSan + Docusaurus build`) |
| **AOSP Tree Integration Modules** (`DOCUMENTED` / `DEVICE-TESTED` pending) | Soong `Android.bp` (`c04`, `01-aidl-hal`, `02-jni-bridge`, `03-aaos-vhal`, `04-car-service`, `track-b`, `track-e`), Treble SELinux policy (`c06`), ACK `.ko` kernel modules (`track-c/03-kmod`, `04-driver`) | Requires an AOSP checkout (`m` + `cvd create`): use **`aosp_cf_x86_64_auto-aosp_current-userdebug`** for AAOS `CarService`/VHAL/HMI (`CabinSenseActivity`), or **`aosp_cf_x86_64_sdv_core-aosp_current-userdebug`** (Android 17 QPR2 / AAOS 26Q4; `sdv_core_cf` on base Android 17) for SDV Core bundles |

### Running Workspace Verification:
```bash
# Verify directory structure and bash syntax in dry-run mode
bash labs/verify.sh --dry-run

# Run verification on a specific scope
bash labs/verify.sh --scope core
```

---

## ⚡ Quickstart Guide for the Web Platform

### 1. Prerequisites
- **Operating System:** Windows 10/11, macOS, or Linux.
- **Node.js:** Version `20.0.0` or higher (`node -v`).
- **Git:** Installed and configured (`git --version`).

### 2. Clone the Repository
```bash
git clone https://github.com/kumar-gouda/The-AOSP-Project.git
cd The-AOSP-Project
```

### 3. Setup Dependencies
```bash
cd aosp-mastery-site
npm install
```

### 4. Run the Development Server
Launch the interactive web application locally:
```bash
npm start
```
The application will automatically open in your default browser at:  
👉 **`http://localhost:3000`**

### 5. Build for Production
```bash
npm run build
```

To preview the production build locally:
```bash
npm run serve
```

### 6. Verify Strict Link Integrity
```powershell
# Windows PowerShell:
$env:STRICT_LINKS="true"; npm run build

# Linux / macOS Bash:
STRICT_LINKS=1 npm run build
```

---

## 🧩 Interactive Platform Features

- **💡 Dual-Mode Glossary (Technical vs. Plain English):** In the [Glossary](https://kumar-gouda.github.io/The-AOSP-Project/docs/glossary), toggle between `[📖 Technical View]` and `[💡 Plain English & Analogies]` across 60 core terms, or switch into **3D flipping flashcard mode** with active recall self-assessment and keyboard shortcuts (`Space` to flip, `Arrow` keys to navigate).
- **🖥️ In-Browser ADB Terminal Sandbox:** Visit the [Terminal Sandbox](https://kumar-gouda.github.io/The-AOSP-Project/terminal) to practice running simulated `adb` and `fastboot` commands against a mock Android 17 / ACK 6.18 GKI device (querying `getprop`, testing `service list`, inspecting `lshal`, toggling SELinux modes, and reading kernel module nodes).
- **⚠️ Developer & Tester Struggle Zones (`<DevGotcha>`):** Every phase documents the exact traps, silent failures, build errors, and gotchas where developers and testers lose days—complete with symptoms, root causes, and verbatim fixes.
- **🔬 Trial & Error Failure Labs (`<TrialErrorLab>`):** Guided hands-on failure drills where learners intentionally break code, observe system crashes (ASan aborts, SIGBUS, SELinux AVC denials, Binder buffer exhaustion, kernel panics), diagnose root causes, and apply fixes.
- **🧰 AOSP & Kernel Debugging Toolkits (`<DebugToolkit>`):** Interactive CLI diagnostic cheat sheets embedded in every phase covering `strace`, `readelf`, `gdbclient.py`, `Perfetto` SQL, `ndk-stack`, `pstore`, `dynamic_debug`, `lshal`, `dumpsys`, and `atest`.
- **📖 Plain English Vocabulary Helpers (`<VocabularyHelper>`):** Relatable real-world analogies explaining dense system concepts for non-native English speakers.
- **📊 Real-Time Competency Map & Local Storage:** Track completed phases, earned XP, and milestone deliverables across Recruit, Builder, Engineer, Architect, and Master tiers. Back up your progress anytime with one-click JSON export/import.
- **🛠️ Comprehensive Pedagogical Units:** Every phase follows a battle-tested structure: `<Hook>`, `<Outcome>`, `<Prereqs>`, `<KeywordSpotlight>`, `<DidYouKnow>`, `<DeepDive>`, `<ConceptComparison>`, `<CodeAnnotator>`, `<DebugToolkit>`, `<DevGotcha>`, `<BreakIt>`, `<TrialErrorLab>`, `<Checkpoint>`, `<Troubleshooting>`, and `<NextMission>`.

---

## 📂 Repository File Tree

```
The-AOSP-Project/
├── .github/
│   ├── CODEOWNERS                      <-- Repository code ownership
│   ├── pull_request_template.md        <-- Verification-focused PR checklist
│   ├── ISSUE_TEMPLATE/                 <-- Bug report & technical correction forms
│   └── workflows/
│       ├── ci.yml                      <-- Strict build, content, shell & lab CI
│       └── deploy.yml                  <-- Automated GitHub Pages deployment
├── labs/                               <-- Hub-and-Spoke C++/C/Rust/Java/Kernel labs
│   ├── verify.sh                       <-- Scope-based automated verification script
│   ├── core/                           <-- Mandatory Core (c00–c07)
│   ├── tracks/                         <-- Specialized tracks (A–E; D planned)
│   │   └── track-a-framework-middleware/
│   │       └── ADR-001-cabinsense.md   <-- Architecture decision record & status vocab
│   └── electives/                      <-- Optional modules
├── aosp-mastery-site/                  <-- Docusaurus Web Application
│   ├── docs/                           <-- 19 Core Units + 3 Stage 0 + 11 Micro-Lessons + intro/changelog/glossary
│   ├── data/
│   │   ├── competency-map.yaml         <-- Single Source of Truth for Skills & Tiers
│   │   ├── glossary-terms.mjs          <-- Shared 60-term Glossary + <Term> data
│   │   └── load-competency-map.mjs     <-- Build-time YAML Schema Validator
│   ├── tests/                          <-- Node built-in unit tests (node --test)
│   ├── src/
│   │   ├── components/
│   │   │   ├── Glossary/               <-- Searchable Dictionary (60 terms) + Flashcards
│   │   │   ├── Term/                   <-- Inline <Term id="..."> glossary popovers
│   │   │   ├── FlowStepper/            <-- Interactive multi-layer flow walkthrough
│   │   │   ├── TerminalSandbox/        <-- Mock ADB / Fastboot Web Terminal
│   │   │   ├── Unit/                   <-- Pedagogical UI components
│   │   │   ├── Roadmap/                <-- Visual Learning Roadmap
│   │   │   └── Progress/               <-- LocalStorage Progress Engine
│   │   └── pages/
│   │       ├── index.js                <-- Hero Landing Page
│   │       ├── roadmap.js              <-- Visual Roadmap Route (/roadmap)
│   │       ├── competency-map.js       <-- Competency Map Route (/competency-map)
│   │       └── terminal.js             <-- Interactive Terminal Route (/terminal)
│   └── docusaurus.config.js            <-- Docusaurus Config with dynamic baseUrl
├── CONTRIBUTING.md                     <-- Contribution & verification guidelines
├── SECURITY.md                         <-- Security reporting policy
├── LICENSE                             <-- Apache 2.0 Open Source License
└── README.md                           <-- Master Documentation & Guide
```

---

## 🔒 Offline-First & Privacy-Respecting

- **No Remote Telemetry:** All learner progress is stored locally in your browser's `localStorage`.
- **JSON Backup:** One-click JSON export and import allows you to back up progress or transfer it across workstations.
- **Zero Third-Party APIs:** Local search operates completely client-side using pre-indexed offline files.

---

## 📜 License

This project is licensed under the **Apache License 2.0**. See the [LICENSE](LICENSE) file for details.  
External references are checked against official Android Open Source Project documentation at [source.android.com](https://source.android.com); see [`ADR-001-cabinsense.md`](labs/tracks/track-a-framework-middleware/ADR-001-cabinsense.md) and each unit for `HOST-TESTED` vs. `DEVICE-TESTED` / author-run-pending status.

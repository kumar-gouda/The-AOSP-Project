// @ts-check

// This runs in Node.js - Don't use client-side code here (browser APIs, JSX...)

/**
 * Hub-and-Spoke curriculum sidebar mirroring labs/ (Core -> Tracks -> Reference).
 * All existing doc routes remain unchanged so internal links stay valid.
 *
 * @type {import('@docusaurus/plugin-content-docs').SidebarsConfig}
 */
const sidebars = {
  curriculumSidebar: [
    'intro',
    {
      type: 'category',
      label: 'Start Here (Stage 0)',
      collapsed: false,
      items: [
        {type: 'doc', id: 'start-here/start-here-big-picture', label: '0.1 Big Picture (6 Layers)'},
        {type: 'doc', id: 'start-here/start-here-follow-one-event', label: '0.2 Follow One Event'},
        {type: 'doc', id: 'start-here/start-here-app-to-systems-mindset', label: '0.3 App → Systems Mindset'},
      ],
    },
    {
      type: 'category',
      label: 'Core Curriculum (All Tracks)',
      collapsed: false,
      items: [
        {
          type: 'category',
          label: 'Core 1 — C++17 & Systems',
          collapsed: true,
          link: {type: 'doc', id: 'phase-minus-1-foundation'},
          items: [
            {type: 'doc', id: 'core/cpp17/core-cpp17-memory-raii', label: '1.1 Stack, Heap & RAII'},
            {type: 'doc', id: 'core/cpp17/core-cpp17-smart-pointers', label: '1.2 Smart Pointers'},
            {type: 'doc', id: 'core/cpp17/core-cpp17-threads-mutexes', label: '1.3 Mutex & RingBuffer'},
          ],
        },
        {type: 'doc', id: 'phase-0-basecamp', label: 'Core 2 — Basecamp & Env'},
        {
          type: 'category',
          label: 'Core 3 — Processes & IPC',
          collapsed: true,
          link: {type: 'doc', id: 'phase-1-systems'},
          items: [
            {type: 'doc', id: 'core/systems-ipc/core-ipc-linux-processes', label: '3.1 Linux Processes & Memory'},
            {type: 'doc', id: 'core/systems-ipc/core-ipc-shm-and-binder', label: '3.2 SHM vs. Binder IPC'},
            {type: 'doc', id: 'core/systems-ipc/core-ipc-binder-parcel-intro', label: '3.3 AParcel Wire Order'},
          ],
        },
        {type: 'doc', id: 'phase-2-build-system', label: 'Core 4 — Soong Build System'},
        {type: 'doc', id: 'phase-3-boot-init', label: 'Core 5 — Boot & Init'},
        {type: 'doc', id: 'phase-5-native-runtime', label: 'Core 6 — Native Runtime'},
        {type: 'doc', id: 'phase-8-security-model', label: 'Core 7 — Security & SELinux'},
        {type: 'doc', id: 'phase-9-debugging-performance', label: 'Core 8 — Debugging & Perf'},
      ],
    },
    {
      type: 'category',
      label: 'Track A — Framework & Middleware',
      collapsed: false,
      items: [
        {
          type: 'category',
          label: 'A1 — AIDL HAL & Binder',
          collapsed: true,
          link: {type: 'doc', id: 'phase-6-hal-binder'},
          items: [
            {type: 'doc', id: 'track-a/aidl-hal/track-a-aidl-level1-to-3', label: 'A1.1 HAL L1 → L2 → L3'},
            {type: 'doc', id: 'track-a/aidl-hal/track-a-aidl-death-recipient', label: 'A1.2 DeathRecipient & dump'},
          ],
        },
        {
          type: 'category',
          label: 'A2 — Framework & CarService',
          collapsed: true,
          link: {type: 'doc', id: 'phase-7-framework-layer'},
          items: [
            {type: 'doc', id: 'track-a/jni-vhal-carservice/track-a-jni-level1-to-3', label: 'A2.1 JNI L1 → L2 → L3'},
            {type: 'doc', id: 'track-a/jni-vhal-carservice/track-a-aaos-vhal', label: 'A2.2 AAOS VHAL'},
            {type: 'doc', id: 'track-a/jni-vhal-carservice/track-a-carservice-integration', label: 'A2.3 CarService Lifecycle'},
          ],
        },
        {type: 'doc', id: 'phase-15-capstone', label: 'A3 — End-to-End Capstone'},
      ],
    },
    {
      type: 'category',
      label: 'Track B — HMI, RRO & Scalable UI',
      collapsed: false,
      items: [
        {type: 'doc', id: 'track-b-hmi-systemui', label: 'B1 — AAOS HMI, RRO & UI'},
      ],
    },
    {
      type: 'category',
      label: 'Track C — BSP & Kernel',
      collapsed: true,
      items: [
        {type: 'doc', id: 'phase-4-kernel-foundations', label: 'C1 — GKI, KMI & Binder Driver'},
        {type: 'doc', id: 'phase-10-kernel-mastery', label: 'C2 — Kernel Modules (.ko)'},
        {type: 'doc', id: 'phase-10-5-drivers', label: 'C3 — Subsystems & Drivers'},
        {type: 'doc', id: 'phase-11-real-device', label: 'C4 — Real Device & Partitions'},
        {type: 'doc', id: 'phase-12-pixel-bringup', label: 'C5 — Pixel Bring-Up'},
      ],
    },
    {
      type: 'category',
      label: 'Track E — Build & Hardening',
      collapsed: true,
      items: [
        {type: 'doc', id: 'phase-13-production-readiness', label: 'E1 — Production Readiness'},
        {type: 'doc', id: 'phase-14-contribution', label: 'E2 — Contribution Workflow'},
      ],
    },
    {
      type: 'category',
      label: 'Reference & Updates',
      collapsed: false,
      items: ['glossary', 'changelog'],
    },
  ],
};

export default sidebars;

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
      label: 'Core Curriculum (All Tracks)',
      collapsed: false,
      items: [
        {type: 'doc', id: 'phase-minus-1-foundation', label: 'Core 1 — C++17 & Systems'},
        {type: 'doc', id: 'phase-0-basecamp', label: 'Core 2 — Basecamp & Env'},
        {type: 'doc', id: 'phase-1-systems', label: 'Core 3 — Processes & IPC'},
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
        {type: 'doc', id: 'phase-6-hal-binder', label: 'A1 — AIDL HAL & Binder'},
        {type: 'doc', id: 'phase-7-framework-layer', label: 'A2 — Framework & CarService'},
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

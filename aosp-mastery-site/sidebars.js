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
        'phase-minus-1-foundation',
        'phase-0-basecamp',
        'phase-1-systems',
        'phase-2-build-system',
        'phase-3-boot-init',
        'phase-5-native-runtime',
        'phase-8-security-model',
        'phase-9-debugging-performance',
      ],
    },
    {
      type: 'category',
      label: 'Track A — Framework & Middleware',
      collapsed: false,
      items: [
        'phase-6-hal-binder',
        'phase-7-framework-layer',
        'phase-15-capstone',
      ],
    },
    {
      type: 'category',
      label: 'Track B — HMI, RRO & Scalable UI',
      collapsed: false,
      items: ['track-b-hmi-systemui'],
    },
    {
      type: 'category',
      label: 'Track C — BSP & Kernel',
      collapsed: true,
      items: [
        'phase-4-kernel-foundations',
        'phase-10-kernel-mastery',
        'phase-10-5-drivers',
        'phase-11-real-device',
        'phase-12-pixel-bringup',
      ],
    },
    {
      type: 'category',
      label: 'Track E — Build & Hardening',
      collapsed: true,
      items: [
        'phase-13-production-readiness',
        'phase-14-contribution',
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

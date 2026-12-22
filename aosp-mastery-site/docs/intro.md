---
id: intro
title: Start Here
sidebar_position: 1
slug: /intro
---

# AOSP Mastery

A free, gamified, project-based path from **C++17 and systems fundamentals** to
**production-grade AOSP, kernel, and real-device development**.

This site is the course. It is a **Docusaurus static site**: it runs locally on
your machine and opens in Chrome or Firefox with no special flags.

## Who this is for

- You know **Java, Kotlin, Python**, and **basic C++**.
- You have **no** systems-programming or Android-internals background.
- You want structure and momentum, not a reference manual to assemble yourself.
- You are willing to run builds on your own machine or VM.

## How to read a unit

Every unit follows the same shape, so you never re-orient:

| Field | What it means |
|-------|---------------|
| **Hook** | Why the unit matters, in plain stakes |
| **Outcome** | The single thing you build by the end |
| **Prerequisites** | Exact tools and prior units assumed |
| **Do This** | Numbered steps with exact commands |
| **Output** | The command and its expected / real terminal output (the TestRunner block) |
| **Why It Worked** | A short, just-in-time explanation |
| **Break It** | A real failure: symptom -> cause -> fix |
| **Checkpoint** | An instant-feedback quick check |
| **Reward** | XP and badge progress |
| **Next Mission** | A link deeper into the skill tree |

## Verified against the official docs

External AOSP facts, build targets, and commands are checked against
[source.android.com](https://source.android.com). Any illustrative mock outputs
or historical pre-Android 16 examples are explicitly labeled in the unit.

## Learning Tools & Navigation

- **[Visual Roadmap](/roadmap)**: See all 19 curriculum units (18 spine phases + Track B), track progress milestones, and inspect XP tiers at a glance.
- **[Competency Map](/competency-map)**: The single source of truth for all 23 competencies and evidence criteria.
- **[Interactive ADB Terminal Sandbox](/terminal)**: Practice running simulated `adb` and `fastboot` commands against an Android 17 / ACK 6.18 GKI mock device directly in your browser.
- **[AOSP Glossary & Flashcards](./glossary)**: Instant lookup for 60 Android, AAOS, Modern C++, kernel, and build system terms with interactive 3D active-recall flashcard mode.
- **Companion Workspace (`labs/`)**: Hub-and-Spoke coding exercises with CMake, Android.bp, and Makefiles in the repository root.
- **[Changelog](./changelog)**: Documentation and verification updates pinned to Android 17 / ACK 6.18.

## Where to go next

New to AOSP or systems programming? Start with the **15-minute visual orientation** before touching C++ or build commands:

1. **[Stage 0.1 — The Big Picture (6 Layers)](./start-here/big-picture)**: See the clickable AOSP/AAOS stack and where every lab lives.
2. **[Stage 0.2 — Follow One Event](./start-here/follow-one-event)**: Trace one 46°C cabin spike from sensor to red HMI banner.
3. **[Stage 0.3 — App → Systems Mindset](./start-here/app-to-systems-mindset)**: Pick your track and map Java/Kotlin habits to C++/Binder.

Then jump into **[Core 00 C++17 On-Ramp (`labs/core/c00-cpp-onramp/`)](https://github.com/kumar-gouda/The-AOSP-Project/tree/master/labs/core/c00-cpp-onramp)** and **[Phase -1 — Foundation](./phase-minus-1-foundation)**, followed by **[Phase 0 — Basecamp](./phase-0-basecamp)**.

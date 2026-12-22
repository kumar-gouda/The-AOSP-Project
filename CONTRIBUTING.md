# Contributing to The AOSP Project

Thank you for helping improve **AOSP Mastery** and the `labs/` companion workspace!

## What Makes a Good Contribution

1. **Primary-source accuracy:** When updating AOSP, Binder, GKI/KMI, SELinux, or AAOS facts, link to primary upstream sources (`source.android.com`, `android.googlesource.com`, Linux kernel docs) and specify the Android/kernel branch (e.g., Android 17 / ACK `android17-6.18`).
2. **Honest verification labels:** Never claim a command, output, or Android build was device-tested unless you ran it and captured verbatim logs. Use the vocabulary in [`ADR-001-cabinsense.md`](labs/tracks/track-a-framework-middleware/ADR-001-cabinsense.md) (`DOCUMENTED`, `STATIC-CHECKED`, `HOST-TESTED`, `DEVICE-TESTED`, `INTEGRATION-TESTED`, `INDEPENDENTLY-REPRODUCED`).
3. **Pedagogical balance:** Keep `<Checkpoint>` quiz options balanced in length (do not make the right answer noticeably longer than distractors). Preserve existing doc comments and keep `<DidYouKnow>` bodies inside JSX children (not ignored props).

## Local Checks Before Opening a PR

Run these checks from the repository root:

```bash
# 1. Verify labs workspace (file checks, bash -n, abi_probe, gki_abi_checker, XML/JSON/Soong/SELinux contracts)
bash labs/verify.sh --scope all

# 2. Validate competency map schema & Node unit tests
node aosp-mastery-site/data/load-competency-map.mjs
node --test aosp-mastery-site/tests/*.test.mjs

# 3. Strict Docusaurus production build (fails on broken links)
cd aosp-mastery-site && STRICT_LINKS=1 npm run build
```

If you edit shell scripts under `labs/`, also run `shellcheck -S warning` when installed.

## Pull Request Expectations

- Fill out the PR template checklist completely.
- State clearly what was **executed** vs. what remains **author-run pending** (e.g., full AOSP `m` build, kernel headers, Cuttlefish boot).
- Keep PRs focused and small enough to review carefully.

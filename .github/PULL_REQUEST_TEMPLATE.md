## What this changes

<!-- One or two sentences. Link the issue if there is one. -->

Closes #

## Why

<!-- What was wrong, or what was missing. Skip if it is obvious. -->

## Checklist

- [ ] Builds with Open Watcom V2 using `-D CMAKE_C_COMPILER=wcl`
- [ ] Zero warnings — the library, tests and examples all build with
      `-wx -we`, and no warning level was lowered to get there
- [ ] Test suite passes under DOSBox-X
- [ ] Behaviour change is covered by a test that would have failed before
- [ ] ANSI C90 only: declarations at the top of a block, `/* */` comments,
      no `//`
- [ ] `docs/` updated if behaviour or the contract changed
- [ ] `CHANGELOG.md` updated under `## [Unreleased]`
- [ ] Commit messages follow Conventional Commits

## Public API

- [ ] This does **not** add, rename or remove anything in
      `include/tape.h`

<!-- If it does, say why here. The API is frozen for 1.x, so an API change
     needs discussion before review. -->

## Hardware

- [ ] Not applicable — core or `file` driver only
- [ ] Tested on real hardware or 86Box, and `docs/HARDWARE.md` updated with
      the exact configuration
- [ ] Touches the `ibm5150` driver but was **not** tested on hardware

<!-- The last box is an acceptable answer. Saying so is what matters. -->

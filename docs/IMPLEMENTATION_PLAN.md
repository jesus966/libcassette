# Implementation Plan

> **Status: completed during the `libcassette` 1.0.0 relaunch. This
> document is preserved as implementation history, not as a task list.**
> Nothing here is outstanding work unless the status table below says so
> explicitly (H4, and the M/L series deferred to a later minor release).

Evidence-based audit results from the pre-relaunch review of the project,
then named `dos-tape-lib`. Retained under `libcassette` for design
traceability: the reasoning behind several decisions frozen in 1.0.0 exists
nowhere else.

## Status after the relaunch import

This document was written when nothing in it had been implemented. That is
no longer true. Read every section below against this table, which is the
authoritative status; the per-item prose has **not** been rewritten, so
where it says "pending" it means pending *as of the audit*, not today.

| Item | Status in `libcassette` 1.0.0 |
|---|---|
| C1 — memory-model mismatch (`-mh` vs `-mc`) | **Resolved at import.** One `TAPE_MEMORY_MODEL` option now drives library, tests and examples; all five models build clean |
| C2 — `file_write()` masking errors | **Applied**, to the six-decision specification below |
| H1 — per-operation error reset | **Applied**, to the four-decision specification below |
| H2 — mode parsing centralised in the core | **Applied**, to the truth table below |
| H3 — documentation contradicts driver behaviour | **Applied as documentation**, per the maintainer decision recorded below. The driver was not changed |
| H4 — `ibm5150_write()` CF/AH handling | **Still open, still gated.** Ships as documented current behaviour. See below and `docs/HARDWARE.md` |
| H5 — `CHANGELOG.md` structure and placeholder links | **Superseded.** `CHANGELOG.md` was rewritten for the relaunch |
| H6 — `yourusername` / `example.com` placeholders | **Superseded.** `CONTRIBUTING.md` was rewritten |
| H7 — no `.github/` directory | **Applied.** See `RELAUNCH_PLAN.md` § 6.3 for the trimmed set actually shipped |
| H8 — documentation gaps | **Applied.** `docs/API.md`, `ARCHITECTURE.md`, `DRIVERS.md`, `HARDWARE.md`, `TESTING.md` |
| H9 — remove `TAPE_HOST_BUILD` | **Applied.** The guard was never imported |
| M1–M8, L1–L8 | **Open.** Candidates for a later minor release |
| R1–R11 | **Rejected, and they stay rejected.** Do not revisit |

## What the relaunch voided

`RELAUNCH_PLAN.md` § 10 supersedes three parts of this document. They are
left in place because deleting them would remove the reasoning, but they
must not be acted on:

- the `Release 1.0.1` / `1.1.0` / `Future 2.0` split — the history was
  rewritten and `1.0.0` re-cut, so there is no patch release to make;
- the `SemVer Review of Release 1.0.1` section — its central worry was that
  H2 changes behaviour for input that currently works, which evaporates
  when there is no effectively-published API to break;
- the `Commit Strategy` section — superseded by `RELAUNCH_PLAN.md` § 8.2.

Everything else below stands as written.

Each item states: Problem, Evidence, Impact, Risk, Type, and whether it is
recommended before the next release.

Verification notes:
- All GitHub configuration claims were verified via the GitHub API
  (2026-07-25): 0 topics, 0 workflows, no `.github/` directory, no branch
  protection on `main`, release `v1.0.0` has 0 assets, default labels only,
  Discussions disabled.
- Claims about IBM PC BIOS INT 15h behavior that cannot be verified from
  this repository are explicitly marked as such.

Maintainer review pass (2026-07-25): implementation order, release
assignment, compatibility annotations and testing strategy added. Two
decisions were revised during this pass:
- **H9**: `TAPE_HOST_BUILD` will be **removed**, not completed (dead
  abstraction with no real user; see revised H9 rationale).
- **H3**: resolved as **documentation-only** for 1.0.1 (no motor-off
  calls added without IBM Technical Reference confirmation).

Compatibility vocabulary used below:
- *Backwards compatible*: no observable change for programs using the
  documented 1.0 API correctly.
- *Source compatible*: existing code recompiles unchanged.
- *Binary compatible*: existing objects link against the new `.lib`
  unchanged. Note: this is a **static** library for a fixed 16-bit
  target; "binary compatible" here means "no relink-visible symbol or
  struct-layout change", not a shared-library ABI guarantee.
- Documentation / GitHub / CI items have no code compatibility impact
  (N/A) unless explicitly stated.

---

# Implementation Order

Ordered by dependency, not by severity. Do not reorder: later steps
assume earlier ones are in place. Each step maps to one commit — see
Commit Strategy for exact commit boundaries.

**Dependency rules enforced by this ordering:**
- No step depends on a later step.
- No step changes an API before its design is fixed in this document.
- No documentation step runs before the code it documents is final.
- **Nothing depends on H4**, because H4 may be deferred at its gate.

1. **C1 — fix the memory model mismatch.** Nothing else is verifiable
   until the project builds and links consistently. Canonical model is
   `-mc` (already decided; see C1). Includes the M7(b) README
   correction, because leaving the README contradicting the build would
   just relocate the defect.
2. **H9 — remove `TAPE_HOST_BUILD`.** Before CI, so the CI design is
   not tempted to build on a broken mechanism.
3. **H7 tier 1 — Open Watcom compile gate.** Depends on C1 (a broken
   build cannot be gated). From here on every change is machine-checked.
   Tier 2 (DOSBox-X runtime) follows at step 7, once there are tests
   worth running.
4. **H1 — per-operation error reset in core dispatch.** Establishes the
   invariant C2 relies on. Must precede C2.
5. **C2 — rewrite `file_write()` error handling.** Depends on H1
   (removes the stale `stream->error` read; assumes clean entry state).
6. **H2 — centralize mode parsing; implement documented
   case-insensitivity.** Touches core + both drivers. After C2 so
   `file.c` is only in flight for one behavioral change at a time.
7. **H7 tier 2 + new tests — DOSBox-X runtime job and the regression
   tests for H1, C2, H2.** Placed here because steps 4-6 are what these
   tests cover. Tests are written against the specifications in this
   document, not reverse-engineered from the new code.
8. **L1 — dead ternary in `ibm5150_read()`.** Independent cleanup;
   deliberately placed before the H4 gate so it is not blocked by it.
9. **H4 gate decision — verify INT 15h AH=03h semantics.** Produces one
   of three recorded outcomes (implement / close-with-comment / defer).
   **This is a decision point, not necessarily a code change.** Its
   outcome determines only two words of H3's documentation wording
   (whether the `motor_on` return-value claim is deleted or made true),
   which is why H3 follows it.
10. **H3, M4, L2, L3, L7, L8 + M7(a,c) — documentation corrections.**
    After all 1.0.1 code work and after the H4 decision, so every
    sentence describes final behavior and is written exactly once.
11. **H5, H6 — CHANGELOG rewrite and CONTRIBUTING placeholder repair.**
    Last of the prose, because the CHANGELOG must enumerate everything
    above, including whether H4 landed.
12. **H8 + M5 — distribution and repo hygiene:** remove `bin/` and the
    generated Doxygen HTML from git, publish binaries as release assets,
    enable Pages. After CI (step 3) so published artifacts are CI-built.
13. **M6 — GitHub configuration package.** Independent of everything;
    last because it blocks nothing. If branch protection forces a
    decision about `develop`, resolve L6 here instead of in 1.1.0.
14. **Tag and publish release 1.0.1** once "Release 1.0.1 Done When" is
    fully satisfied.
15. **1.1.0 track (only after 1.0.1 ships):** M1 (`tape_open_ex`), M2
    (`tape_strerror`), M3 (const-correctness), L4, L5, L6 if not already
    done, then **M8 last** — documentation consolidation only once the
    1.1.0 API surface is frozen.

# Release 1.0.1

Bug fixes, incorrect documentation, and distribution problems only.
No API signature changes, no new symbols, no behavior changes beyond
aligning code with already-documented behavior.

| Item | Summary | Type |
|---|---|---|
| C1 | Memory model `-mh`/`-mc` mismatch | build bug |
| C2 | `file_write()` masks padding failure as success | bug |
| H1 | Per-operation error reset (enforce documented contract) | bug |
| H2 | Mode case-insensitivity per docs + centralize parsing | bug + refactor |
| H4 | Map CF/AH in `ibm5150_write()` (verification-gated) | bug (scoped) |
| H9 | Remove dead `TAPE_HOST_BUILD` flag | cleanup |
| H3 | Motor documentation contradictions (doc-only resolution) | docs |
| H5 | Rewrite CHANGELOG.md | docs |
| H6 | Fix CONTRIBUTING placeholders | docs |
| M4 | Document 256-byte block semantics in public API docs | docs |
| M7 | README: badge link, memory-model section (with C1) | docs |
| L1 | Dead ternary in `ibm5150_read()` | cleanup |
| L2 | Wrong variable names in `tape.h` examples | docs |
| L3 | Qualify "ANSI C90 compliant" claim | docs |
| L7 | `tape_error()` doc omits stored -5 | docs |
| L8 | Document optional-vs-mandatory vtable ops | docs |
| H7 | CI (compile gate + DOSBox-X runtime) | infra |
| H8 | Release assets; remove `bin/` from git | distribution |
| M5 | Remove Doxygen HTML from git; GitHub Pages | infra |
| M6 | GitHub configuration package | infra |

Note on H2: `"rW"`/`"Rw"` previously opened read-only and will now open
read/write. This is a behavior change **toward the documented API**
("Case-insensitive", `tape.h:216`) and is therefore treated as a bug fix,
not a breaking change. Called out explicitly in the 1.0.1 changelog.

# Release 1.1.0

Additive API and UX improvements only. No changes to existing
signatures except M3's struct-field const qualification (source
compatible for the dominant usage; see M3).

| Item | Summary |
|---|---|
| M1 | `tape_open_ex()` with `tape_error_t *err` out-parameter |
| M2 | `tape_strerror()` |
| M3 | `const char *filename`; fix `GET_DRIVER_CONFIG` const-cast |
| M8 | Single-source API documentation (header-only authoritative) |
| L4 | Commit `.clang-tidy` (or drop NOLINT comments) |
| L5 | Rename `private` member → `priv` (internal) |
| L6 | Document (or delete) the `develop` branch model |

# Future / 2.0

Breaking changes and documented-behavior changes only. None of these
are scheduled; they are recorded so 2.0 design starts from evidence.

- **R1 revisited**: invalid mode strings fail (`tape_open` → NULL)
  instead of silently falling back to read-only.
- **R2 revisited**: distinct `TAPE_EOF` status separated from
  `TAPE_ERR_TIMEOUT` (only if hardware semantics allow distinguishing
  them, which INT 15h does not — may remain rejected forever).
- **Host-build support** (formerly the intent behind `TAPE_HOST_BUILD`,
  removed in H9): a portable build of core + file driver for fuzzing or
  native unit testing. Requires portability work in `file.c`
  (`<dos.h>`, `delay()`) **and** an explicit `TAPE_DATA_MAX_SIZE` clamp
  in the core, because on 32/64-bit hosts `UINT_MAX` no longer enforces
  the <64KB driver contract (see R10). Only justified if a concrete
  consumer (fuzzing target) materializes; DOSBox-X CI already covers
  functional testing with higher fidelity.
- **R8 revisited**: unambiguous error channel for `tape_error(NULL)`.

---

# Commit Strategy

One commit per implementation-order step. **Every commit must build
cleanly with `-wx -we` and pass the existing test suite**; no commit may
leave the tree in a state where the library does not compile. Commits
are ordered so each can be reviewed — and reverted — in isolation.

Commit message format follows CONTRIBUTING's existing convention
(`[type] Short description`, types `feat/fix/docs/test/refactor/perf/
build`). Do not invent new types.

**Commit 1 — `[build] Align memory model on -mc across all targets`**
- `CMakeLists.txt`: `-mh` → `-mc`, fix the misleading comment.
- `README.md`: memory-model section only (M7 part b).
- Scope: build configuration + the one doc paragraph that contradicts
  it. Nothing else.
- Reviewable question: *does everything now compile and link with one
  model?*

**Commit 2 — `[refactor] Remove unused TAPE_HOST_BUILD flag`**
- `src/internal.h`: delete the `#ifndef`/`#endif` guard around
  `ibm5150_ops`.
- Pure deletion. Object code must be byte-identical; state that in the
  commit body.

**Commit 3 — `[build] Add Open Watcom compile gate (CI tier 1)`**
- `.github/workflows/` only. No source changes.
- Includes the memory-model consistency guard check.

**Commit 4 — `[fix] Reset stream->error at the start of each operation`**
- `src/tape.c`: reset in `tape_read`/`tape_write` per H1 spec.
- `src/internal.h`: contract text updated with the new guarantee.
- No driver changes in this commit.
- Reviewable question: *is the reset in the right place relative to the
  NULL guard and the validation block?*

**Commit 5 — `[fix] Do not report success when block padding fails`**
- `src/drivers/file.c`: `file_write()` rewritten per the C2 spec
  (local `status`, deleted lines 388 and 392-394, single exit path).
- Docblock of `file_write()` updated to state the
  `return == nmemb` + error case.
- Reviewable question: *can any path still reach `TAPE_SUCCESS` after a
  failed `fwrite`?*

**Commit 6 — `[fix] Parse tape mode in the core, case-insensitively`**
- `src/tape.c`: `tape_parse_mode()` helper + use in `tape_open()`.
- `src/drivers/file.c`, `src/drivers/ibm5150.c`: delete local parsing,
  read `stream->mode`, add `(void)mode;` where it becomes unused.
- `src/internal.h`: contract text ("stream->mode is already set...").
- This is the only commit that may change observable behavior for a
  valid input (`"rW"`/`"Rw"`); say so explicitly in the commit body.

**Commit 7 — `[test] Add regressions for error reset, padding failure
and mode matrix`**
- `tests/` only: new cases per Testing Strategy, plus any harness
  end-of-run marker needed by CI tier 2.
- Separate from commits 4-6 so reviewers can verify the tests fail
  against the pre-fix code (note the verification in the commit body).

**Commit 8 — `[build] Add DOSBox-X runtime test job (CI tier 2)`**
- `.github/workflows/` + the host-side result parser.
- May be marked non-blocking initially; flip to blocking in a follow-up
  one-line commit once stable.

**Commit 9 — `[refactor] Remove redundant ternary in ibm5150_read`**
- `src/drivers/ibm5150.c`, one expression. Independent of H4.

**Commit 10 — (conditional) `[fix] Map BIOS status in ibm5150_write`**
- **Only if the H4 gate passed.** Commit body must contain the three
  verification answers. If the gate outcome was "cannot fail", this
  becomes a `[docs]` commit adding the explanatory comment instead.

**Commit 11 — `[docs] Correct motor, block-format and API reference
inaccuracies`**
- `include/tape.h` (H3, M4, L2, L7), `src/internal.h` (L8),
  `README.md` (M7 a+c, L3), `src/drivers/file.c` header comment (M4).
- Prose only. No behavioral change. Large but trivially reviewable
  because it contains zero code edits.

**Commit 12 — `[docs] Rewrite CHANGELOG and fix CONTRIBUTING
placeholders`**
- `CHANGELOG.md` (full rewrite, adds the 1.0.1 section),
  `CONTRIBUTING.md` (clone URL, security contact).

**Commit 13 — `[build] Stop tracking build artifacts and generated
docs`**
- Remove `bin/` and `docs/doxygen/html/` from the index; update
  `.gitignore`; add the Pages deployment workflow.
- Large diff, single trivial purpose. Must be its own commit so it never
  obscures a code review.

**Repository/GitHub configuration (M6)** is not a commit — it is web-UI
and API configuration — except for the files it adds
(`.github/ISSUE_TEMPLATE/`, `PULL_REQUEST_TEMPLATE.md`, `SECURITY.md`,
`CODEOWNERS`, `FUNDING.yml`), which land as:

**Commit 14 — `[docs] Add issue/PR templates, SECURITY and CODEOWNERS`**

**Rules that apply to every commit above:**
- One purpose per commit; if a commit needs the word "and" twice in its
  subject, split it.
- Never mix a behavioral fix with a documentation sweep.
- Never mix an artifact-removal commit with anything else.
- Each commit compiles; commits 4-6 additionally keep the existing test
  suite green (the *new* tests arrive in commit 7 — acceptable because
  the fixes are specified in advance, and commit 7's body records that
  the new tests were verified to fail before commits 4-6).

---

# SemVer Review of Release 1.0.1

Per-item confirmation that everything scheduled for 1.0.1 is genuinely a
patch. Question set: *is it a patch? does it change documented behavior?
can it break existing programs?*

| Item | Patch? | Changes documented behavior? | Can break existing programs? | Verdict |
|---|---|---|---|---|
| C1 | Yes | No — restores the documented `-mc` | Only for users who linked the accidental `-mh` build, which never matched the docs | Stays |
| C2 | Yes | No — implements the documented partial-write contract | Only programs relying on a false success report | Stays |
| H1 | Yes | No — enforces a promise already in `tape.h:53-55` | Only programs relying on undocumented stale error state | Stays |
| H2 | Yes | **Yes, narrowly** — `"rW"`/`"Rw"` now honored as documented | A program passing `"rW"` and *wanting* read-only would now get read/write | Stays — see note below |
| H4 | Yes, if it lands | No — populates an already-documented error channel | Could surface errors previously invisible | Stays **only if** its gate passes; else 1.1.0 |
| H9 | Yes | No | No — private header, identical object code | Stays |
| H3, M4, M7, L2, L3, L7, L8 | Yes | Corrects docs to match code | No — no code changes | Stay |
| L1 | Yes | No | No — provably identical result | Stays |
| H5, H6 | Yes | No | No | Stay |
| H7 | Yes | No | No — CI only | Stays |
| H8, M5, M6 | Yes | No | Distribution change only (binaries move to release assets) | Stay |

**Justification for keeping H2 in a patch release.** It is the only
1.0.1 item that changes behavior for an input that previously "worked".
It stays because: (a) `tape.h:216` documents mode as case-insensitive,
so the current behavior is a defect, not a contract; (b) the affected
inputs are exactly `"rW"` and `"Rw"`, spellings no rational caller uses
deliberately to request read-only; (c) the change grants *more* access,
so a stream that worked continues to work — reads still succeed on a
read/write stream. The residual risk is a program that relied on writes
being rejected as a safety net, which is not a documented guarantee.
Announce it explicitly in the CHANGELOG under "Fixed".

**Items explicitly excluded from 1.0.1 on SemVer grounds** (verified, no
change needed): M1 and M2 add public symbols → 1.1.0. M3 tightens a
public struct field → 1.1.0. L5 renames a private struct member but
touches files 1.0.1 already modifies → deferred to 1.1.0 to limit churn.
R1/R2/R8 change documented behavior → 2.0 at the earliest.

---

# Testing Strategy

No tests are implemented in this phase. This section defines what must
exist after the 1.0.1 changes land. All tests below use the **file
driver** unless marked HW; the existing suite (`tests/test_*.c`,
`test_common.h` harness) is the base and its conventions (8.3 names,
`TEST_ASSERT_*`, temp-file cleanup) are kept.

## Execution environments

1. **CI compile gate (host, cross-compiling):** Open Watcom v2 on
   ubuntu-latest, `cmake -G "Watcom WMake"`, full build of library +
   examples + tests with `-wx -we`. Catches C1-class regressions and
   warning regressions. No execution.
2. **CI runtime (DOSBox-X headless):** run the DOS test executables
   inside DOSBox-X with a null video/audio driver. **Constraint (do not
   design around it later):** DOS `ERRORLEVEL` does not propagate to the
   host process exit code. Therefore the runner must (a) redirect each
   test's stdout to a mounted results file (`TESTS > RESULTS.TXT`), and
   (b) a host-side script parses `RESULTS.TXT` for `[FAIL]` /
   the `Failed: 0` summary line and sets the job status. `RUNTESTS.BAT`
   may need a variant that writes a machine-parsable final marker; that
   variant is part of the H7 work.
3. **Manual / release-gate (86Box or PCem, and real hardware when
   available):** the only environments where the ibm5150 driver
   executes. DOSBox/DOSBox-X do **not** emulate INT 15h cassette
   services, so ibm5150 runtime behavior is untestable in CI — this is a
   permanent, documented limitation. A short manual test checklist
   (open/read/write/motor on 86Box with a cassette image) becomes part
   of the release checklist in CONTRIBUTING.

## Existing tests affected

- `test_read_write.c`, `test_error_handling.c`, `test_eof_detection.c`:
  re-run unchanged after H1/C2 — they encode the documented contract and
  must keep passing. Any assertion that accidentally depends on stale
  error state (none found on inspection, but verify) must be fixed to
  the documented per-operation semantics.
- `test_open_close.c`: extended by the H2 cases below.
- `tests/CMakeLists.txt`: the decorative `add_test` entries are either
  wired to the DOSBox-X wrapper or removed (H7 decision: wire them).

## New tests required

**C2 / H1 — file_write error paths (highest value):**
- Padding-failure masking regression test: restructured `file_write()`
  must be organized so the padding loop reports through the same local
  status as the main loop; unit-test the observable contract: after any
  failed write, `tape_error()` != `TAPE_SUCCESS` **and** return value
  reflects only durably written elements. Disk-full is not portably
  forceable on DOS; acceptable proxy: write to a read-only-reopened file
  handle scenario or a full RAM-disk in the emulator image (documented
  as best-effort; the structural refactor is the real defense).
- Stale-state test: perform a read to EOF (`TAPE_ERR_TIMEOUT` set), then
  a valid write on an `"rw"` stream; assert the write succeeds fully and
  `tape_error()` == `TAPE_SUCCESS`. This directly encodes the H1
  invariant and fails on today's code.
- Partial-final-block test: write 100 bytes; close; verify file size is
  exactly 256 and padding byte equals last data byte (locks in the
  documented emulation format).

**H2 — mode parsing:**
- Matrix test: `"r","R","w","W","rw","RW","rW","Rw"` each open with the
  expected `stream->mode` observable behavior (read works / write works
  as appropriate). `"rW"`/`"Rw"` are the regression cases.
- Invalid mode (`"x"`, `""`) still falls back to read-only (documented
  1.0 behavior, preserved — R1).

**H4 — ibm5150 write CF/AH mapping (manual, 86Box):**
- On a machine profile *without* cassette support: `tape_open` must
  already fail (existing behavior); if a scenario exists where open
  succeeds but write sets CF, assert `tape_error()` maps per
  `map_ibm5150_ah_response`. Exploratory: enumerate AH values 86Box
  actually returns and record them in the driver comments.
- On a 5150 profile with cassette image: full write/rewind/read
  round-trip; assert data integrity and `TAPE_SUCCESS`.

**C1 — memory model:**
- No unit test; the CI compile gate *is* the test: library, examples and
  tests all build with the same `-mc` flag and link without warnings.
  Add a CI grep-check that exactly one memory-model flag appears across
  the CMake files (cheap guard against re-divergence).

**H9 — TAPE_HOST_BUILD removal:**
- CI grep-check: the symbol no longer appears anywhere in the tree.

**Edge cases to add regardless of the above:**
- `tape_write`/`tape_read` with `size*nmemb == 65535` (max legal on
  16-bit) and with `size=65535, nmemb=2` (must fail
  `TAPE_ERR_INVALID_PARAM` via the overflow check).
- Read from a file whose size is not a multiple of 256 (must set
  `TAPE_ERR_INVALID_DATA`; locks in documented format validation).
- `tape_close()` return propagation when `fclose` fails is untestable
  portably; excluded with rationale.

---

# Critical

## C1. Memory model mismatch: library built with `-mh` (huge), labeled "compact"

**Problem.** The root build compiles the library with the Watcom `-mh` flag
(huge memory model) while the inline comment claims it is the compact model.
Examples and tests are compiled with `-mc` (compact). Linking objects built
with different memory models produces linker errors or, worse, silent
pointer-size mismatches at runtime. The README additionally states the
library default is `-mc`, contradicting the actual flag.

**Evidence.**
- `CMakeLists.txt:33` — `-mh          # Compact memory model`
- `examples/CMakeLists.txt:14` and `tests/CMakeLists.txt` — `-mc`
- `README.md` ("Memory Models" section) — "compiled with **compact memory
  model** (`-mc`) by default"

**Impact.** Critical — affects every consumer following the documented build
instructions; the README itself warns that model mismatch causes linker
errors.

**Risk.** Low. Decide the intended model (`-mc` per README) and align flag,
comment, README, and the examples/tests. Verify with a full build.

**Type.** Bug (build system).

**Compatibility.** N/A for API. **Relink-visible**: consumers must use a
library built with the same model as their application; standardizing on
`-mc` matches what the README always promised, so anyone following the
docs is unaffected. Anyone who linked against the accidental `-mh` build
successfully was already off the documented path.

**Recommendation.** Yes — before any next release. This is the single most
likely cause of a broken out-of-the-box experience. **Release: 1.0.1
(step 1 of the implementation order).**

## C2. `file_write()` masks padding-write failure as full success

**Problem.** When the final partial block is padded to 256 bytes and an
`fwrite()` of a padding byte fails (e.g., disk full), `stream->error` is set
to `TAPE_ERR_INVALID_DATA` and the loop breaks — but at that point
`bytes_written` already equals `total_bytes`, so the final
`if (bytes_written == total_bytes) stream->error = TAPE_SUCCESS;` overwrites
the error and the function returns the full element count. A disk-full
condition during padding is reported as complete success, and the resulting
file is not a multiple of 256 bytes, which later reads reject with
`TAPE_ERR_INVALID_DATA`.

**Evidence.** `src/drivers/file.c:380-394` — error set at line 384, then
unconditionally overwritten at lines 392-394 because `bytes_written` was
already incremented to `total_bytes` at line 373.

**Impact.** High — silent data-integrity failure in a driver whose purpose
is faithful tape emulation.

**Risk.** Low. The rewrite is local to one function; no signature, no
caller, no other driver is affected.

**Implementation specification (normative — do not improvise).**

*File to modify:* `src/drivers/file.c`, function `file_write()` only.

*Decision 1 — what determines success.* A single function-scoped local
`tape_error_t status = TAPE_SUCCESS;`. **`bytes_written` must never be
used to infer success.** Every failing `fwrite()` (payload or padding)
assigns `status` and breaks out to the single exit path.

*Decision 2 — what the padding contributes.* Padding bytes are **format
overhead, not user payload**. They must therefore:
- never be added to `bytes_written` (they already aren't — preserve
  this), and
- **be able to fail the operation**, because a block that is not 256
  bytes long is not a valid tape block. A padding failure is a real
  failure even though every user byte reached the file.

*Decision 3 — when `TAPE_SUCCESS` is assigned.* Exactly once, at
initialisation of `status`. The final
`if (bytes_written == total_bytes) stream->error = TAPE_SUCCESS;` block
(current lines 392-394) is **deleted outright**. The single exit path is:

```c
stream->error = status;
return bytes_written / size;
```

*Decision 4 — when the error is preserved.* Always: `status` is only
ever written on failure, so any failure survives to `stream->error`.
With H1 in place, `stream->error` was already reset to `TAPE_SUCCESS` by
the core before the driver ran, so this assignment is a plain
overwrite — no read-modify-write, no dependence on prior state.

*Decision 5 — failure after part of the data was written.* Return value
is `bytes_written / size` (complete elements whose payload bytes reached
the file) and `tape_error()` is non-`TAPE_SUCCESS`. This is the
documented partial-write contract (`tape.h`: "Partial writes indicate
disk full or I/O error"). **Explicitly: the caller can observe
`return == nmemb` together with an error**, when all payload bytes were
written but the trailing padding failed. That combination is legal, is
already the documented model for reads (`tape.h:280-281`: "If return
value = nmemb, it doesn't guarantee all data is valid. Check
tape_error()"), and must be stated in `file_write()`'s docblock as part
of this change.

*Decision 6 — the stale read at line 388.* The
`if (stream->error != TAPE_SUCCESS) break;` after the padding loop is
**deleted** and replaced by a check on `status`. This is the H1
dependency: never consult `stream->error` to drive control flow.

*Explicitly out of scope:* changing the 256-byte block format, the
choice of fill byte (last payload byte), or the `TAPE_ERR_INVALID_DATA`
code used for I/O failures. Those are existing documented behavior.

**Type.** Bug.

**Compatibility.** Backwards compatible, source compatible, binary
compatible. Behavior changes only in the failure case that is today
falsely reported as success — a case the documented API already covers
("Partial writes indicate disk full or I/O error").

**Recommendation.** Yes. **Release: 1.0.1 (after H1; order step 5).**

---

# High Priority

## H1. Non-uniform error-state model (`stream->error` not reset per operation)

**Problem.** `tape.h` promises: "Each operation overwrites stream->error.
Errors do not accumulate." In practice, drivers only assign
`stream->error` on failure or on *complete* success, so a partially
successful operation after a prior failure can leave, or interact with,
stale state. Concretely, `file_write()` reads `stream->error` at
`file.c:388` (`if (stream->error != TAPE_SUCCESS) break;`) — a value
potentially left over from a *previous* operation (e.g., the
`TAPE_ERR_TIMEOUT` produced by the library's own recommended EOF idiom in
"rw" mode). Today the observable outcome happens to be benign, but the
invariant the public documentation promises is not actually enforced
anywhere.

**Evidence.** `include/tape.h:53-55` (promise); `src/tape.c` read/write
dispatch (no reset); `src/drivers/file.c:307-309, 388, 392-394` (success
only set on full completion; stale read at 388).

**Impact.** Medium-high — latent correctness trap for every future driver;
directly enables bugs of the C2 class.

**Risk.** Low. Behavior change is strictly toward the documented
contract.

**Implementation specification (normative).**

*Files to modify:* `src/tape.c` (`tape_read`, `tape_write`) and
`src/internal.h` (contract text). The stale read in `file.c:388` is
removed as part of C2, not here.

*Decision 1 — which functions reset.* **Only `tape_read()` and
`tape_write()`.** These are the two functions `tape.h:53-55` describes
as "each operation overwrites stream->error". `tape_close()`,
`tape_error()`, `tape_motor_on()` and `tape_motor_off()` do **not**
touch `stream->error`: `tape_error()` is a pure accessor, and the motor
functions return their status directly rather than storing it — that is
existing documented behavior (`tape.h:437-438`) and must be preserved.

*Decision 2 — exact placement.* Immediately after the
`stream == NULL` guard and **before** the mode/parameter validation:

```c
if (stream == NULL || stream->ops->read == NULL) {
    return 0;
}
stream->error = TAPE_SUCCESS;   /* new: per-operation reset */
if (!(stream->mode & TAPE_MODE_READ)) {
    stream->error = TAPE_ERR_INVALID_PARAM;
    ...
```

Placing it after the NULL guard keeps NULL-stream calls side-effect
free; placing it before validation means the core's own
`TAPE_ERR_INVALID_PARAM` assignments still land correctly. **Do not**
place it after validation — that would erase the validation errors.

*Decision 3 — does this break existing drivers?* **No.** Confirmed by
inspection of both drivers: neither reads `stream->error` at entry, and
both write it on their own failure paths. The only place any driver
*reads* `stream->error` is `file.c:388`, which C2 deletes. After this
change the core guarantees drivers a clean `TAPE_SUCCESS` on entry,
which is strictly weaker as an assumption than what drivers do today
(they assume nothing).

*Decision 4 — ownership boundary is unchanged.* The core sets
`TAPE_SUCCESS` (the neutral value) and its own validation errors before
dispatch; from the moment `ops->read`/`ops->write` is entered, the
driver is the sole owner of `stream->error`. Core and driver errors are
never merged or combined — the core never inspects what the driver
stored, and the driver never inspects what the core stored. Record this
sentence in `internal.h`'s "Function Contracts" block as the new
guarantee: *"GUARANTEED: stream->error has been reset to TAPE_SUCCESS
before this call; the driver owns it from entry to return."*

**Type.** Bug / architecture.

**Compatibility.** Backwards compatible with the *documented* contract
(the header already promises per-operation overwrite). Source and binary
compatible. Observable change: after a successful operation following a
failed one, `tape_error()` reliably returns `TAPE_SUCCESS` where drivers
previously could leave stale values. Code relying on stale error state
relied on undocumented behavior.

**Recommendation.** Yes. **Release: 1.0.1 (before C2 — C2's fix builds on
this invariant; order step 4).**

## H2. Mode parsing: documented case-insensitivity is not implemented; logic duplicated per driver

**Problem.** `tape.h` documents mode as "Case-insensitive", but both drivers
match only `"rw"` and `"RW"` via `strcmp`; `"rW"` and `"Rw"` silently fall
back to read-only. Additionally, the identical parsing block is duplicated
in both drivers, guaranteeing future divergence and forcing every new
driver to re-implement it.

**Evidence.** `include/tape.h:216` ("Case-insensitive"); duplicated blocks
at `src/drivers/file.c:205-214` and `src/drivers/ibm5150.c:233-240`.

**Impact.** Medium — doc/code divergence with silent wrong behavior
(`"rW"` opens read-only instead of read/write) plus structural duplication.

**Risk.** Low-medium. Touches the core and both drivers in one change;
mitigated by the mode matrix test (see Testing Strategy).

**Implementation specification (normative).**

*Files to modify:* `src/tape.c` (parsing helper + `tape_open`),
`src/internal.h` (contract text), `src/drivers/file.c` and
`src/drivers/ibm5150.c` (delete their parsing blocks).

*Decision 1 — no new public API.* Confirmed: this adds **zero** public
symbols. `tape_open()`'s signature is unchanged and `mode` remains a
`const char *`. The helper is a `static` function inside `tape.c` and is
not declared in any header. No new enum, no new type, nothing installed.

*Decision 2 — the parsing rule, exhaustively.* A `static int
tape_parse_mode(const char *mode)` in `tape.c` returning mode flags,
implemented with a local ASCII case-fold (C90 has no `strcasecmp`; use
`tolower()` from `<ctype.h>` on each character, or compare both cases
explicitly). The complete truth table — implement exactly this:

| Input (any letter case) | Result |
|---|---|
| `"r"` | `TAPE_MODE_READ` |
| `"w"` | `TAPE_MODE_WRITE` |
| `"rw"` | `TAPE_MODE_READ \| TAPE_MODE_WRITE` |
| `NULL`, `""`, anything else | `TAPE_MODE_READ` (documented fallback) |

So `"r"`, `"R"`, `"w"`, `"W"`, `"rw"`, `"RW"`, `"rW"`, `"Rw"` are the
eight accepted spellings. **`"wr"` is NOT accepted** — it falls back to
read-only. Rationale: `tape.h:212-214` documents the accepted strings as
`"r"`, `"w"`, `"rw"` and their case variants; `"wr"` was never accepted
by the existing `strcmp` logic either, so treating it as invalid
preserves 1.0 behavior exactly. Do not "improve" this.

*Decision 3 — invalid modes still fall back to read-only.* Confirmed and
required. `tape_open()` must **not** start returning NULL for unknown
mode strings — that is R1, explicitly deferred to 2.0. A caller passing
`"banana"` gets a working read-only stream, exactly as in 1.0.0.
`NULL` mode is included in the fallback (defensive: today `file.c:205`
would call `strcmp(NULL, ...)` and crash, so this is a small robustness
gain that comes free).

*Decision 4 — where the flags are applied.* `tape_open()` assigns
`stream->mode = tape_parse_mode(mode);` **before** calling
`ops->open(...)`, replacing the current unconditional
`stream->mode = TAPE_MODE_READ;` initialisation at `tape.c:138`.

*Decision 5 — what drivers do afterwards.* The `open()` vtable signature
**keeps its `const char *mode` parameter** (changing it would churn the
driver contract for no benefit and break the documented driver template
in CONTRIBUTING). Drivers must no longer parse it; they read
`stream->mode` instead:
- `file.c`: derive the `fopen` string from the flags —
  `READ|WRITE` → `"r+b"`, `WRITE` → `"wb"`, otherwise `"rb"`. Delete
  lines 205-214's parsing, keep the fopen-mode mapping.
- `ibm5150.c`: delete lines 233-240 entirely; it has no further use for
  the mode.
- Drivers **must not** overwrite `stream->mode`. Add to `internal.h`'s
  contract block: *"GUARANTEED: stream->mode is already set from the
  mode string before open() is called. Drivers must treat it as
  read-only input."* (This replaces the current contract line "Sets
  stream->mode based on mode string", which becomes false.)

*Decision 6 — the `mode` parameter becomes unused in `ibm5150_open()`.*
Silence the warning the same way the codebase already does elsewhere:
`(void)mode;` (see `file.c:111` precedent). Required because the build
uses `-wx -we`.

**Type.** Bug (case-insensitivity) + technical debt (duplication).

**Compatibility.** Source compatible, binary compatible. **Behavior
change, deliberate:** `"rW"` and `"Rw"` currently open read-only and will
open read/write. This moves the implementation *toward* the documented
API (`tape.h:216`, "Case-insensitive"), so it is classified as a bug fix
rather than a breaking change. Any program that passed `"rW"` and
depended on getting a read-only stream was depending on a documented-as-
impossible state. Must be called out explicitly in the 1.0.1 changelog.
The invalid-mode fallback to read-only is **preserved** (see R1).

**Recommendation.** Yes. **Release: 1.0.1 (order step 6).**

## H3. Public documentation contradicts driver behavior (motor handling, motor_on failure)

**Problem.** Three documented behaviors do not match the code:

1. `tape.h` (`tape_close`): "turns off the motor (for real hardware)" —
   but `ibm5150_close()` explicitly documents "This function does not turn
   off the motor" and does not call it.
2. `ibm5150.c` doc for `ibm5150_read()`: "Returns 0 ... if
   ibm5150_motor_on() fails" — the code ignores the return value of
   `ibm5150_motor_on()` entirely (`ibm5150.c:297`).
3. `ibm5150.c:251`: read "turns it off after reading" — no motor-off call
   exists in the read path.

**Unverifiable from the repository:** whether BIOS INT 15h AH=02h/03h turns
the motor off automatically at completion (the note at `ibm5150.c:208-209`
about the BIOS's internal 500 ms motor delay suggests the BIOS manages the
motor). This must be confirmed against the IBM PC Technical Reference
before deciding whether to change *code* or *documentation*. Do not add
motor-off calls without that confirmation — they may be redundant or
harmful (extra motor wear from on/off cycles is a documented concern,
`ibm5150.c:30-31`).

**Evidence.** `include/tape.h:357-358`; `src/drivers/ibm5150.c:251,
258-260, 296-298, 376-378`.

**Impact.** Medium-high — users of real hardware make decisions (motor
wear, tape positioning) based on documentation that is wrong on at least
one side.

**Risk.** Low if resolved as a documentation fix; medium if resolved as a
code change (requires hardware/emulator validation on 86Box/PCem).

**Type.** Documentation / bug (whichever side is wrong).

**Compatibility.** As scheduled for 1.0.1: **documentation only** — fully
backwards, source and binary compatible. Adding motor-off calls to the
driver would be a behavior change on real hardware and is therefore
**explicitly out of scope for 1.0.1**; it may only be considered after
the BIOS semantics are confirmed on hardware/86Box, and would then be a
1.1.0 item with its own evaluation.

**Maintainer decision (review pass).** Resolve by correcting `tape.h` to
describe what the driver actually does, not by changing the driver. The
rationale: the BIOS is the authority on motor state during INT 15h
AH=02h/03h, the driver's own notes indicate the BIOS applies its own
motor handling, and adding redundant motor-off calls risks extra motor
on/off cycles — a wear concern the driver itself documents
(`ibm5150.c:30-31`). Documenting reality is zero-risk; changing hardware
behavior on unverified assumptions is not.

**Recommendation.** Yes. **Release: 1.0.1 (documentation only; order
step 8).**

## H4. `ibm5150_write()` ignores BIOS carry flag / AH status

**Maintainer review pass — semantics re-examined before approval.** The
first audit called this a critical bug; that was wrong. Four distinct
failure classes must be separated, and only one of them is actionable:

1. **Data errors (bad recording, dropouts, tape damage on write).**
   *Not detectable.* The cassette BIOS write routine performs no
   read-after-write verification. The library already documents this
   precisely: `tape.h:323` lists "Write error occurred (**not applicable
   to IBM 5150 cassette**)". Reporting success here is a correct,
   deliberate, documented design decision. **No change. Do not "fix".**
2. **Absence of cassette hardware / incompatible BIOS.** Already handled
   at open time: `ibm5150_open()` probes with a motor-off call and fails
   the open (`ibm5150.c:242-243`). By the time `write` runs, hardware
   presence has been established. This is why the practical severity is
   low.
3. **Invalid-command / BIOS-refusal conditions signalled via CF=1.**
   This is the only genuinely unhandled class. The read path maps it
   (`ibm5150.c:309-311` via `map_ibm5150_ah_response`); the write path
   discards `outregs.x.cflag` and `outregs.h.ah` entirely and hardcodes
   `stream->error = TAPE_SUCCESS` (`ibm5150.c:363`).
4. **`ibm5150_motor_on()` failure before the write.** Return value
   ignored (`ibm5150.c:352`), while the driver's own docblock claims
   otherwise. Overlaps with H3; resolve consistently.

**Problem (final scope).** Not "write cannot detect errors" — it
legitimately cannot. The defect is the **asymmetry**: identical BIOS
status registers are interpreted on read and discarded on write, and
`stream->error` is force-set to `TAPE_SUCCESS` rather than left
reflecting what the BIOS reported.

**Evidence.** `src/drivers/ibm5150.c:361-364` (write: unconditional
success) vs `src/drivers/ibm5150.c:306-311` (read: CF/AH mapped);
`include/tape.h:323` (data errors documented as inapplicable).

**Unverifiable from this repository — blocking precondition.** Which AH
values INT 15h AH=03h can return, and under what conditions CF is set on
a machine where AH=01h previously succeeded. **This item must not be
implemented until that is confirmed** against the IBM PC Technical
Reference (BIOS listing) and observed on 86Box/PCem. If confirmation
shows AH=03h cannot meaningfully fail once the open-time probe passed,
downgrade this item to a code comment documenting *why* the write path
deliberately ignores status, and close it.

**Impact.** Low-to-medium (revised down from the first audit's
"critical"). Failure class 3 is rare and partially pre-empted by class
2's open-time probe; classes 1 and 2 are non-issues.

**Risk.** Medium — higher than the code size suggests. Mapping CF/AH
could start surfacing errors on hardware/emulator combinations that
currently report success, i.e. it can turn working programs into
error-reporting programs if the BIOS sets CF benignly. This is precisely
why the semantics must be confirmed first.

**Type.** Bug (narrowly scoped) / internal consistency.

**Compatibility.** Source and binary compatible. **Behavior change in
the error-reporting channel only**: `tape_error()` may return a non-zero
code after a write where it previously always returned `TAPE_SUCCESS`.
Return-value semantics of `tape_write()` are unchanged. Permitted within
1.0.x because the documented API already declares `tape_write` may
report errors; but if verification reveals a plausible benign-CF case on
common hardware, defer to 1.1.0 rather than risk a regression in a patch
release.

**BLOCKING GATE — this item is frozen until all three are satisfied.**
No code may be written for H4 until a maintainer has recorded, in the
pull request description, the answers to all of the following:

1. **IBM PC Technical Reference / BIOS listing.** The documented
   register contract of INT 15h AH=03h: which conditions set CF, and
   the complete set of AH values returned. Cite the manual section or
   the BIOS listing address.
2. **Real BIOS behavior.** Confirmation that the cited contract matches
   the actual 5150 BIOS code path (the listing is reproduced in the
   Technical Reference appendix; read the routine, do not infer it from
   the register table alone).
3. **Emulator observation.** Observed CF/AH values from 86Box or PCem
   for at least: (a) a successful write to a mounted cassette image,
   (b) a write on a machine profile where cassette support is absent,
   if that state is reachable after a successful `tape_open()`.

**Prohibited reasoning for this item.** Do **not** implement by analogy
with other BIOS services — including INT 13h disk, INT 15h AH=02h
(cassette read, whose AH codes are already mapped in this driver), or
any other INT 15h subfunction. The cassette write service is not
required to share the read service's error taxonomy, and
`map_ibm5150_ah_response()` currently encodes read semantics. If
verification shows the write service returns a different or empty set of
AH codes, the mapping function must be split or specialised rather than
reused — that decision is part of the verification outcome, not an
implementation detail to be improvised.

**Possible outcomes, all acceptable — decide from evidence:**
- *Confirmed meaningful CF/AH on write:* implement the mapping, scoped
  exactly as above.
- *Confirmed that AH=03h cannot fail once the open-time probe passed:*
  **close this item without code**, replacing it with a comment in
  `ibm5150_write()` recording why status is deliberately ignored, plus
  a matching note in `tape.h`. This outcome is a legitimate result, not
  a failure to deliver.
- *Verification inconclusive:* defer to 1.1.0 and leave the code
  untouched. Never ship a guess.

**Recommendation.** Yes, **conditionally**. **Release: 1.0.1 only if the
gate above is fully satisfied before the release branch is cut;
otherwise defer to 1.1.0.** Scope is strictly CF/AH mapping plus
resolving the `motor_on` return-value claim (with H3); do **not**
attempt write-data verification — that is impossible by BIOS design and
correctly documented as such.

**Note for scheduling:** because H4 may be deferred, no other item may
depend on it. H3's documentation fix and L1's cleanup both touch
`ibm5150.c` and are therefore specified to be independently applicable
(see their entries).

## H5. Rewrite CHANGELOG.md (content is inverted and contains template links)

**Problem.** The file's sections appear in reverse order line-by-line
(content precedes its own headings; "### Added" appears *after* its list;
"## [1.0.0]" near the bottom). The release links point to
`github.com/yourusername/dos-tape-lib`. The file is effectively unreadable
and demonstrably unreviewed — a severe trust signal for any evaluator.

**Evidence.** `CHANGELOG.md:2-3` (yourusername links); overall structure
(e.g., lines 39/124 vs. the lists above them, lines 136-139 footer at the
bottom instead of top).

**Impact.** High (trust/professional image), zero functional impact.

**Risk.** None. Pure documentation rewrite in Keep-a-Changelog order.

**Type.** Documentation.

**Compatibility.** N/A — no code involved.

**Recommendation.** Yes. **Release: 1.0.1 (order step 9; must include the
1.0.1 entries, so it is written after the code work is settled).**

## H6. Fix placeholders in CONTRIBUTING.md

**Problem.** `git clone https://github.com/yourusername/dos-tape-lib.git`
and `maintainer@example.com` are unsubstituted template placeholders. A
contributor following the instructions literally clones a non-existent
repository; the security contact address is fake.

**Evidence.** `CONTRIBUTING.md:141, 582`.

**Impact.** High (trust, contributor onboarding).

**Risk.** None.

**Type.** Documentation.

**Compatibility.** N/A — no code involved.

**Recommendation.** Yes. **Release: 1.0.1 (order step 9).** Can be done
at any time; it is pure repair of unreviewed template text.

## H7. Add CI (GitHub Actions): compile gate, then emulated runtime tests

**Problem.** The repository has zero workflows, yet CONTRIBUTING requires
"All tests pass on MS-DOS" and "No compiler warnings with -we" —
currently unverifiable claims. Additionally, the `add_test`/CTest
registration in `tests/CMakeLists.txt:70-75` is decorative: the test
binaries are 16-bit DOS executables that cannot be executed by the host
that builds them, so `ctest` can never run them.

**Evidence.** GitHub API: `actions/workflows` total_count = 0;
`tests/CMakeLists.txt:70-75`; `CONTRIBUTING.md` PR checklist.

**Maintainer review pass — realistic strategy.** GitHub Actions cannot
run DOS binaries directly; a DOS emulator is mandatory for any runtime
testing. The first audit's one-line "run tests under headless DOSBox" was
too glib. Split CI into two independent tiers so that tier 1 is always
green and cheap, and tier 2's fragility can never block basic
verification:

**Tier 1 — compile gate (mandatory, blocking, fast).**
- ubuntu-latest, Open Watcom V2 installed from the official release
  tarball (pinned to a specific version, not "latest", so the gate is
  reproducible), `WATCOM`/`PATH`/`INCLUDE` exported per CONTRIBUTING.
- `cmake -G "Watcom WMake" -DCMAKE_SYSTEM_NAME=DOS
  -DCMAKE_SYSTEM_PROCESSOR=I86` + `wmake`; build library, examples and
  tests with `-wx -we` so any new warning fails the build.
- Guard check: assert a single, consistent memory-model flag across all
  CMake files (protects C1 from silently regressing).
- This tier alone already delivers most of the value: it would have
  caught C1 and it enforces the warnings-as-errors promise.

**Tier 2 — runtime tests (blocking once stable; file driver only).**
- **DOSBox-X, not DOSBox.** Rationale: DOSBox-X supports headless
  operation and automated exit (`-exit` with a startup batch), has far
  better file-system and DOS-compatibility fidelity, and is packaged for
  Linux CI. Plain DOSBox is aimed at gaming, is awkward to drive
  headlessly, and offers no advantage here.
- **Known constraint that the implementation must design around:** DOS
  `ERRORLEVEL` does **not** propagate to the emulator's host exit code.
  The job therefore must (a) mount the build output, run the tests
  redirecting output to a file on the mounted drive, exit the emulator,
  then (b) parse that file host-side for `[FAIL]` markers and the
  `Failed: 0` summary, and fail the job accordingly. A machine-parsable
  end-of-run marker should be added to the test harness output as part
  of this work.
- **Scope limit, permanent:** only the file driver can be tested here.
  Neither DOSBox nor DOSBox-X emulates INT 15h cassette services, so the
  ibm5150 driver has **no automatable coverage**. State this explicitly
  in the workflow file and in CONTRIBUTING rather than leaving future
  contributors to rediscover it.

**Explicitly rejected CI options** (recorded so this is not re-litigated):
- *Native host build of core + file driver* (would enable fast native
  unit tests and sanitizers): rejected for now — it is exactly the
  `TAPE_HOST_BUILD` idea being removed in H9. It requires real
  portability work in `file.c` (`<dos.h>`, `delay()`) plus a
  `TAPE_DATA_MAX_SIZE` clamp (R10), for a fidelity *loss* versus tier 2.
  Revisit only if fuzzing becomes a goal (see Future / 2.0).
- *86Box/PCem in CI*: rejected — requires copyrighted BIOS ROM images
  that cannot be committed or redistributed. 86Box stays as a manual
  release-gate step.

**Impact.** High — no automated verification of anything the project
promises.

**Risk.** Low; purely additive. Tier 2 should be introduced
non-blocking (`continue-on-error`) for its first few runs, then made
blocking once the output-parsing path proves stable. The decorative
CTest entries must be either wired to the tier-2 wrapper or deleted;
leaving them advertising a non-existent capability is not acceptable.

**Type.** CI.

**Compatibility.** N/A — no library code changes. Tier 2 may require a
small addition to the test harness output (an end-of-run marker), which
affects `tests/` only, never the shipped library.

**Recommendation.** Yes. **Release: 1.0.1 (order step 3 — after C1, so
the gate has a working build to protect; before the remaining code
fixes, so they land verified).** Tier 1 is mandatory for 1.0.1; tier 2
may land during the 1.0.1 cycle or immediately after, but must not
delay the release if emulator automation proves troublesome.

## H8. Publish release assets; remove committed binaries from git

**Problem.** Release `v1.0.0` has zero assets and a 31-character body,
while the compiled artifacts (`bin/tapec.lib` ... `bin/tapes.lib`,
`bin/examples/*.exe`) are committed to git instead. This is the inverse of
the project's own documented release process ("Create GitHub release with
binaries (all memory models)", CONTRIBUTING.md). Committed binaries bloat
history and will go stale silently. Note: shipping prebuilt `.lib` files
*is* valuable for the retrocomputing audience — the fix is to move them to
release assets, not to stop providing them.

**Evidence.** GitHub API (release assets: `[]`); `git ls-files` shows
`bin/*.lib`, `bin/examples/*.exe` tracked.

**Impact.** High (distribution, repo hygiene).

**Risk.** Low. Attach binaries to the existing v1.0.0 release (or a 1.0.1),
then remove `bin/` from the index and add it to `.gitignore`.

**Type.** GitHub / hygiene.

**Compatibility.** N/A for the API. Note for consumers: removing `bin/`
from the repository means users who cloned to obtain the `.lib` files
must switch to the release page. This is a distribution change, not an
API change, and must be announced in the release notes.

**Recommendation.** Yes. **Release: 1.0.1 (order step 10; after CI, so
the published binaries are CI-built rather than hand-built).**

## H9. Remove the dead `TAPE_HOST_BUILD` flag

**Problem.** `internal.h` guards the `ibm5150_ops` extern declaration
with `#ifndef TAPE_HOST_BUILD`, implying host (non-DOS) builds are
supported for the file driver. But `tape_get_ops()` in `tape.c`
references `&ibm5150_ops` unconditionally, so defining the macro
produces a compile error. Nothing in the build system ever defines it.
As shipped it is a dead, misleading feature flag.

**Evidence.** `src/internal.h:127-130` (the guard); `src/tape.c:84-94`
(no corresponding guard); repository-wide grep finds `TAPE_HOST_BUILD`
in `internal.h` only — one occurrence, zero users, zero build wiring.

**Maintainer review pass — decision reversed.** The first plan proposed
*completing* the mechanism as a foundation for CI. On re-examination
that is the wrong call, for three reasons:

1. **No real user.** No build target, no test, no documentation and no
   contributor workflow references it. It is an abstraction with zero
   consumers — exactly the kind of speculative generality a maintained
   C project should refuse to carry.
2. **Completing it is not cheap and not free of risk.** A genuine host
   build needs `file.c` freed from `<dos.h>`/`delay()`, plus an explicit
   `TAPE_DATA_MAX_SIZE` clamp in the core, because on 32/64-bit hosts
   `UINT_MAX` no longer enforces the <64KB driver contract (R10). That
   is a real portability project, not a flag fix.
3. **It buys less than the alternative.** Its only concrete benefit was
   cheaper CI, and H7 tier 2 (DOSBox-X) delivers *higher-fidelity*
   testing — the actual 16-bit target — without any portability
   surgery.

Therefore: **delete the `#ifndef`/`#endif` guard and the macro**, leaving
`ibm5150_ops` unconditionally declared, which matches what `tape.c` has
always assumed. If a native host build is ever genuinely wanted (for
fuzzing or sanitizers), it should be designed deliberately as a Future /
2.0 item with the portability work costed in — not resurrected from a
vestigial `#ifndef`.

**Impact.** Low functionally (the flag is unreachable today), medium for
clarity: it currently misleads a reader into believing host builds are a
supported configuration.

**Risk.** Very low. Removing an always-taken `#ifndef` branch cannot
change the produced object code for any existing build.

**Type.** Cleanup / dead-code removal.

**Compatibility.** Backwards, source and binary compatible. The macro is
in a **private, non-installed** header, so no consumer can be relying on
it. Identical compiled output for all existing configurations.

**Recommendation.** Yes. **Release: 1.0.1 (order step 2 — before CI, so
the CI design is not tempted to build on a broken mechanism).**

---

# Medium Priority

## M1. Expose failure cause from `tape_open()`

**Problem.** `tape_open()` returns NULL with "no error information
available" (documented). Callers cannot distinguish invalid config vs. out
of memory vs. hardware not found — three cases with different user-facing
remedies (the header's own example comment shows the ambiguity: "Could be:
invalid config, out of memory, or hardware error").

**Evidence.** `include/tape.h:224-225, 247`; `src/tape.c:122-148`.

**Impact.** Medium (usability).

**Risk.** Must be additive to avoid breaking 1.0 API: e.g., an optional
`tape_error_t *err` out-parameter on a new `tape_open_ex()`, keeping
`tape_open()` as-is. Avoid global error state (against the project's
no-hidden-state style).

**Type.** API improvement.

**Compatibility.** Backwards compatible, source compatible, binary
compatible — **provided it is implemented as a new symbol**
(`tape_open_ex()`), leaving `tape_open()` untouched as a thin wrapper.
Changing `tape_open()`'s own signature would be a breaking change and is
explicitly out of scope until 2.0.

**Recommendation.** Yes. **Release: 1.1.0** (additive; must not ship in a
patch release since it adds public API surface).

## M2. Add `tape_strerror()`

**Problem.** No way to render error codes as human-readable strings; every
application reinvents the mapping. Already identified by the author
(CHANGELOG "Planned for v1.1.0").

**Evidence.** `CHANGELOG.md` (planned section); absence in `tape.h`.

**Impact.** Medium (usability).

**Risk.** None; additive. Return `const char *` to static strings (no
allocation, C90-safe).

**Type.** API improvement.

**Compatibility.** Backwards compatible, source compatible, binary
compatible (new symbol only). Return `const char *` pointing to static
storage — no allocation, no ownership transfer, C90-safe, and callable
after any operation without affecting stream state.

**Recommendation.** Yes. **Release: 1.1.0.**

## M3. Const-correctness: `tape_file_config.filename` and `GET_DRIVER_CONFIG`

**Problem.** (a) `filename` is `char *` although the driver copies it
(`file.c:197-202`), forcing users to cast away const or copy string
literals. (b) `GET_DRIVER_CONFIG` casts away the constness of the
`const tape_config *` argument (`internal.h:34-37`), silently granting
drivers write access to caller-owned config.

**Evidence.** `include/tape.h:150`; `src/internal.h:34-37`;
`src/drivers/file.c:197-202` (copy proves const is safe).

**Impact.** Low-medium (API hygiene; latent misuse enabled by (b)).

**Risk.** Low. `char *` → `const char *` in a struct field is
source-compatible for the dominant usage (assigning literals/arrays);
strictly it is an API signature change, so schedule for 1.1 and note it in
the changelog. The macro fix is internal-only.

**Type.** API improvement / cleanup.

**Compatibility.** Split by part:
- (a) `char *filename` → `const char *filename` in a **public struct**:
  source compatible for the dominant usage (assigning string literals or
  arrays) and binary compatible (no layout change — same pointer size).
  It can break compilation of code that *reads* the field into a
  `char *` variable, which is a legitimate if unusual pattern. That
  residual risk is why it belongs in 1.1.0 with an explicit changelog
  note, not in a patch release.
- (b) `GET_DRIVER_CONFIG` const-cast fix: internal header only — fully
  compatible, invisible to consumers.

**Recommendation.** Yes. **Release: 1.1.0** (note (a) in the changelog as
a source-level tightening).

## M4. Surface the 256-byte block/discard semantics in the public documentation

**Problem.** The file driver deliberately emulates IBM 5150 block behavior:
reads consume whole 256-byte blocks and *discard* the unrequested remainder
of the final block; files must be multiples of 256 bytes. This is
documented as design in `file.c`'s internal header comment and hinted at in
README troubleshooting, but it is **absent from the public API docs**
(`tape.h` `tape_read`), where a stdio-conditioned user will assume
`fread`-like byte positioning and silently lose data. On re-audit this was
reclassified from "bug" to "deliberate design, insufficiently documented".

**Evidence.** `src/drivers/file.c:11-16, 231-263, 276-305` (design +
implementation); `include/tape.h` `tape_read` docs (no mention);
`README.md` (only a troubleshooting hint: "File must be multiple of 256
bytes").

**Impact.** Medium — the most likely real-world foot-gun for new users.

**Risk.** None (documentation only).

**Type.** Documentation.

**Compatibility.** N/A — documentation only; the behavior being
documented is unchanged and deliberate (see R9).

**Recommendation.** Yes. **Release: 1.0.1 (order step 8).** This is the
highest-value documentation item in the plan: it addresses the most
likely real-world user error.

## M5. Remove generated Doxygen HTML from git; publish via GitHub Pages

**Problem.** ~180 generated HTML/JS files under `docs/doxygen/html/` are
version-controlled. Every regeneration will produce thousand-line diffs
that drown code review. Meanwhile GitHub Pages is disabled — the exact
feature designed to host this output.

**Evidence.** `git ls-files` (209 files under `docs/`+`bin/`+`.idea` class);
GitHub API `has_pages: false`.

**Impact.** Medium (maintainability, review noise).

**Risk.** Low. Remove from index, add to `.gitignore`, add a
docs-deployment workflow (pairs naturally with H7).

**Type.** Hygiene / GitHub.

**Compatibility.** N/A for the API. Consumers who read documentation from
a clone must switch to the published Pages site; announce alongside H8 in
the release notes.

**Recommendation.** Yes. **Release: 1.0.1 (order step 10, together with
H8).**

## M6. GitHub repository configuration package

**Problem.** Verified missing/misconfigured: no topics (primary
discoverability lever on GitHub); no `.github/` (no issue templates, no PR
template, no CODEOWNERS); no SECURITY.md (despite CHANGELOG having a
"Security Advisories" section and CONTRIBUTING mentioning a security email);
no FUNDING.yml (despite a Buy-Me-a-Coffee button in README); no branch
protection on `main`; default labels only; Discussions disabled while
CONTRIBUTING says "Discussions: For general questions".

**Evidence.** GitHub API queries (2026-07-25), all 404/empty as listed.

**Impact.** Medium (discoverability, contributor experience, coherence).

**Risk.** None; all additive configuration. Suggested topics: `msdos`,
`retrocomputing`, `ibm-pc`, `cassette`, `c`, `ansi-c`, `open-watcom`,
`bios`, `8086`, `vintage-computing`. Either enable Discussions or remove
the reference from CONTRIBUTING.

**Type.** GitHub.

**Compatibility.** N/A — repository configuration only.

**Recommendation.** Yes. **Release: 1.0.1 (order step 11).** Independent
of all code work and blocks nothing, hence last; topics in particular are
the cheapest discoverability win available.

## M7. README fixes: broken license badge link, memory-model section

**Problem.** (a) The MIT badge links to the relative path `MIT` (broken):
`[![License: MIT](...)](MIT)`. (b) The "Memory Models" section must be
reconciled with whatever C1 decides (currently claims `-mc` default while
the build uses `-mh`). (c) The version badge is hardcoded and will go
stale; consider a tag-driven badge.

**Evidence.** `README.md:2, 74-84`.

**Impact.** Low-medium (first-impression quality).

**Risk.** None.

**Type.** Documentation.

**Compatibility.** N/A — documentation only.

**Recommendation.** Yes. **Release: 1.0.1 (order step 8).** Part (b) is
not optional: shipping C1 without correcting the README's memory-model
section would simply relocate the contradiction.

## M8. Single-source API documentation (header only)

**Problem.** Every public function is documented twice — fully in `tape.h`
and again, differently, in the `.c` files. The duplicates have already
diverged (see H3 items 2-3; also `tape.c`'s `tape_version` docblock
duplicating the header's). Duplication guarantees future divergence.

**Evidence.** Compare `include/tape.h:169-201` with `src/tape.c:19-50`;
divergences cited in H3.

**Impact.** Medium (maintainability; doc trustworthiness).

**Risk.** Low. Keep authoritative API docs in `tape.h`; reduce `.c`
docblocks to implementation notes (`@internal` is already used in `tape.c`
— apply the policy consistently).

**Type.** Documentation / technical debt.

**Compatibility.** N/A — comments only; no declarations change.

**Recommendation.** Yes. **Release: 1.1.0 (last item of the cycle).**
Deliberately *not* in 1.0.1: consolidating documentation while 1.0.1 is
still changing behavior would mean rewriting it twice. Note that the
1.0.1 documentation fixes (H3, M4, L2, L3, L7, L8) must be applied to
the header regardless — M8 is the later structural consolidation, not a
prerequisite for them.

---

# Low Priority

All Low items are individually trivial. The compatibility position for
the group: **L1, L2, L3, L6, L7, L8 are backwards/source/binary
compatible** (comments, docs or a provably no-op expression). **L4 and
L5 touch no public declaration** either. None of them can break a
consumer. Release assignment is stated per item.

## L1. Dead ternary in `ibm5150_read()`

`(size == 1) ? transferred : (transferred / size)` — both branches are
identical when `size == 1`. Replace with `transferred / size`.
Evidence: `src/drivers/ibm5150.c:314`. Type: cleanup.
Compatibility: backwards/source/binary compatible — provably identical
result for every input; integer division by 1 is the identity.
Risk: none. **Release: 1.0.1, order step 8 — standalone commit.**
Deliberately **not** bundled with H4: H4 may be deferred at its gate,
and this cleanup must not be held hostage to that decision.

## L2. Incorrect variable names in `tape.h` doc examples

Examples declare `tape_t *t` but then call `tape_close(stream)` /
`tape_error(stream)`; the snippets do not compile as written.
Evidence: `include/tape.h:292-304, 340-347`. Type: documentation.
Compatibility: N/A (comments). Risk: none. **Release: 1.0.1.**

## L3. Qualify the "ANSI C90 compliant" claim

The core (`tape.c`, `tape.h`) is ANSI C90; the drivers necessarily use
non-ANSI platform facilities (`<dos.h>`, `__far`, `int86x`, `delay`;
`<conio.h>` and `halloc` in examples/README). "ANSI C90 compliant -
Maximum portability" as a headline feature overstates it. Suggested
wording: "ANSI C90 core with platform-specific drivers".
Open question to settle during C1 work (**unverified**): whether
Watcom's `-za` genuinely accepts `__far` in these translation units or
is silently relaxed — if `-za` is in fact incompatible with the driver
sources, that is a build-flag finding to record, not a code change.
Evidence: `README.md:10`, `CMakeLists.txt:38`, `src/drivers/ibm5150.c`.
Type: documentation. Compatibility: N/A. **Release: 1.0.1.**

## L4. Add `.clang-tidy` (or remove NOLINT comments)

The sources carry `NOLINTNEXTLINE` annotations for clang-tidy checks, but
no `.clang-tidy` configuration exists in the repo — the referenced
tooling is not reproducible by contributors. Either commit the config or
drop the comments. Note: with H9 removing the host-build flag, clang-tidy
cannot actually compile the DOS-specific drivers on a host, so a realistic
scope is linting `tape.c`/`tape.h` only, or simply deleting the
annotations. Decide during implementation; deleting is acceptable and
cheapest. Evidence: `grep NOLINT` in `src/`. Type: tooling.
Compatibility: N/A. **Release: 1.1.0.**

## L5. `private` member name vs. `extern "C"` in internal.h

`internal.h` carries `extern "C"` guards (declaring C++-inclusion intent)
but `struct tape_stream` has a member named `private`, a C++ keyword —
the header cannot compile as C++. Since the header is internal and never
installed, impact is minimal; still, either rename the member (e.g.
`priv`) or remove the guards, so the intent is consistent.
Evidence: `src/internal.h:16-18, 55`. Type: cleanup.
Compatibility: backwards/source/binary compatible for consumers —
`tape_stream` is defined in a **private, non-installed** header, so its
member names are not part of the public API. Mechanical change touching
both drivers. **Release: 1.1.0** (kept out of 1.0.1 to avoid churn in
files that 1.0.1 is already modifying).

## L6. Document the branching model

A `develop` branch exists (currently identical to `main`) but no document
explains the flow; CONTRIBUTING describes feature/release branches
without mentioning `develop`. State the model, or delete the branch.
Evidence: `git branch -a`; `CONTRIBUTING.md` release process.
Type: documentation. Compatibility: N/A. **Release: 1.1.0** (or earlier
if branch protection in M6 forces the decision — M6 must know which
branches to protect, so settle it there if so).

## L7. `tape_error()` doc omits `TAPE_ERR_INVALID_PARAM` as a stored value

The value list in `tape_error()`'s docblock skips -5, yet read/write
validation stores `TAPE_ERR_INVALID_PARAM` into `stream->error`
(`tape.c:162, 167, 172`). Evidence: `include/tape.h:398-405`.
Type: documentation. Compatibility: N/A. **Release: 1.0.1.**

## L8. Align defensive NULL checks with the vtable contract

`internal.h` states NULL ops pointers "are not allowed and will cause
undefined behavior", yet `tape.c` defensively checks `ops->read == NULL`,
`ops->write == NULL`, `ops->close`, and `ops->motor_on/off == NULL` (the
last two even *succeeding* on NULL). Resolution: **document, do not
delete.** The motor_on/off NULL-means-no-op behavior is genuinely useful
for future non-motorised drivers; declare in `internal.h` which ops are
mandatory (open/read/write/close) and which are optional
(motor_on/motor_off, NULL = no-op returning `TAPE_SUCCESS`).
Evidence: `src/internal.h:63-64`; `src/tape.c:157, 186, 221, 249, 265`.
Type: documentation / cleanup. Compatibility: N/A if resolved as
documentation (recommended); removing the checks would be a robustness
regression and is not proposed. **Release: 1.0.1.**

---

# Rejected

Proposals evaluated and declined, with reasons. Items marked
*"revisited"* in the Future / 2.0 section are rejected **for the 1.x
line only**; the rest are rejected outright. None of these should be
re-opened without new evidence.


## R1. Make invalid mode strings fail (`tape_open` → NULL)

**Rejected for 1.x.** The fallback to read-only on invalid mode is
explicitly documented public behavior (`tape.h:216-217`: "Invalid modes
default to read-only"). It is a design choice I disagree with (silent
fallback hides caller bugs), but it is *not* a bug, and changing it now is
a breaking change against a released 1.0.0 API. Revisit for 2.0. Recorded
here as a design opinion, per audit policy.

## R2. Distinct `TAPE_EOF` status instead of `TAPE_ERR_TIMEOUT`

**Rejected.** The conflation of end-of-tape with timeout is a deliberate,
prominently documented design decision (`tape.h` "Differences from stdio"
and "Detecting End-of-Data") grounded in the hardware reality that the
BIOS cannot distinguish "no more data" from "no data detected". Changing
the error taxonomy would be a breaking change with no objective robustness
gain. Design opinion, not a defect.

## R3. Replace the `tape_config` union with versioned structs / setter functions

**Rejected.** The union is a theoretical ABI risk (its size changes when
any driver's config grows), but this is a *statically linked* library for
a fixed 16-bit target; there is no shared-library ABI to protect. The
proposed cure (config objects, setters) adds API surface and complexity
contrary to the project's stdio-like simplicity. Reconsider only if a
dynamically loaded form ever exists.

## R4. Redesign driver registration (self-registration, plugin table, etc.)

**Rejected.** Adding a driver touches four files (enum, union, extern,
switch), which is honestly documented step-by-step in CONTRIBUTING. At the
realistic scale of this project (a handful of drivers, C90, 16-bit
constraints, no dynamic loading), the explicit switch is simpler and more
auditable than any registration machinery. Not a defect at this scale.

## R5. Re-number the release to 0.x

**Rejected — and retracted from the first audit.** v1.0.0 is published and
tagged; renumbering downward would violate SemVer and confuse any existing
consumer more than it helps. The correct path is disciplined 1.0.x patches
and additive 1.1 features as planned above.

## R6. Motor-state arbitration across multiple streams

**Rejected.** The cassette motor is global hardware state while streams are
per-handle, so two open ibm5150 streams can interleave motor calls. In
practice: MS-DOS is single-tasking, the BIOS manages the motor during
read/write (per the driver's own notes; full BIOS behavior unverifiable
from the repo), and nothing in the intended usage opens two hardware
streams. A singleton/refcount would add complexity for a scenario with no
demonstrated failure mode. Documenting "one hardware stream at a time" is
sufficient (can ride along with M4/H3 doc work).

## R7. Deduplicate per-driver `tape_delay_ms` validation into the core

**Rejected — original observation withdrawn.** Config contents are
driver-specific by design; the core cannot validate a union without
knowing the driver's schema, and pushing per-field validation into the
core would invert the ownership model. Each driver validating its own
config is the correct architecture. (Mode parsing is different — the mode
string is core-level API, hence H2.)

## R8. Change `tape_error(NULL)` returning `TAPE_ERR_INVALID_PARAM`

**Rejected.** The ambiguity (a NULL stream is indistinguishable from a
stream whose last error was `TAPE_ERR_INVALID_PARAM`) is real but
documented, and any signature change is breaking. Callers who pass NULL
here have already lost. At most, a doc sentence noting the ambiguity —
folded into M8 if desired. Design opinion.

## R9. Treat file-driver "discarded remainder" / 256-multiple requirement as a bug

**Rejected — original observation reclassified.** The first audit called
this silent data loss. Re-verification shows it is the *point* of the
driver: it deliberately emulates IBM 5150 BIOS block semantics
(`file.c:11-16`: "Emulates linear tape with fixed 256-byte blocks"), and
the read/write pair is self-consistent (writes pad to 256, reads consume
256). The genuine deficiency is public-documentation visibility, which is
handled as M4. The behavior itself stays.

## R10. "Core overflow check contradicts the <64KB driver contract"

**Rejected — original observation was incorrect.** On the 16-bit DOS
target, `UINT_MAX == 65535`, so the check `nmemb > UINT_MAX / size` in
`tape.c:171, 200` guarantees `size * nmemb <= 65535 < 64KB`, exactly
satisfying the contract in `internal.h:81`. The contract only weakens on
hypothetical 32/64-bit host builds — which currently cannot even compile
(see H9). Once H9 lands, add an explicit `TAPE_DATA_MAX_SIZE` clamp so the
contract holds on all build targets; until then there is no defect on any
buildable configuration.

## R11. Add `tape_clearerr()` / `tape_eof()` / `tape_seek()` stdio parity

**Rejected preemptively** (implied by "stdio-like" comparisons). Their
omission is individually justified in `tape.h`'s "Differences from stdio"
section with hardware-grounded reasoning. This is the strongest design
writing in the project; parity for parity's sake would degrade it.

---

# Definition of Done

## Release 1.0.1 Done When

Verifiable checklist. Every line must be objectively checkable by
someone who did not write the code.

**Build**
- [ ] `cmake -G "Watcom WMake" -DCMAKE_SYSTEM_NAME=DOS
      -DCMAKE_SYSTEM_PROCESSOR=I86` + `wmake` completes from a clean
      tree with no errors.
- [ ] Zero compiler warnings: the build uses `-wx -we`, so any warning
      is a hard failure — confirm the flags are still present in all
      three CMake files and that the build genuinely reached completion.
- [ ] Exactly one memory-model flag (`-mc`) appears across
      `CMakeLists.txt`, `examples/CMakeLists.txt`, `tests/CMakeLists.txt`.
- [ ] Library, all three examples and all five test executables build.

**Tests**
- [ ] All pre-existing tests (`TVER`, `TOPEN`, `TRW`, `TERR`, `TEOF`)
      pass unchanged in behavior.
- [ ] New tests exist and pass: stale-error-state test (H1), padding
      failure / no-false-success test (C2), 8-spelling mode matrix plus
      invalid-mode fallback test (H2).
- [ ] The H1 and C2 regression tests were verified to **fail** against
      pre-fix code (recorded in the relevant commit body).
- [ ] CI tier 1 is green on `main`.
- [ ] CI tier 2 is green, or explicitly deferred with a tracking issue
      linked from the release notes.

**Code**
- [ ] `grep -r TAPE_HOST_BUILD` returns nothing.
- [ ] No occurrence of `stream->error` being *read* to drive control
      flow in any driver.
- [ ] No mode-string parsing remains in `src/drivers/`.
- [ ] No public symbol was added, removed or changed signature
      (diff `include/tape.h` declarations against v1.0.0 to confirm).

**Documentation consistency**
- [ ] `tape.h` contains no statement contradicted by driver code — in
      particular the motor claims (H3) and the `tape_error()` value list
      (L7) are correct.
- [ ] The 256-byte block/discard semantics appear in the **public**
      `tape_read`/`tape_write` documentation (M4).
- [ ] Every code example in `tape.h` and `README.md` uses consistent
      variable names and would compile (L2).
- [ ] `README.md` memory-model section matches the build; the MIT badge
      link resolves (M7).
- [ ] `CONTRIBUTING.md` contains no `yourusername` and no
      `example.com` (H6).
- [ ] `CHANGELOG.md` is in correct Keep-a-Changelog order, links resolve
      to the real repository, and contains a 1.0.1 section that names
      the H2 behavior change and the H8 distribution change.
- [ ] `internal.h` contract text matches the code after H1 and H2.

**Release**
- [ ] `TAPE_VERSION_MAJOR/MINOR/PATCH` and `TAPE_VERSION_STRING` read
      1/0/1 and `"1.0.1"`; `CMakeLists.txt` project VERSION matches.
- [ ] Tag `v1.0.1` created on `main`.
- [ ] GitHub release published with the `.lib` binaries attached as
      assets (all memory models built), and release notes describing the
      behavior and distribution changes.
- [ ] `bin/` and `docs/doxygen/html/` are no longer tracked; both are in
      `.gitignore`.
- [ ] GitHub Pages serves the Doxygen output; repository topics are set.
- [ ] Manual 86Box/PCem smoke check of the ibm5150 driver recorded in
      the release PR (open, write, read-back, motor on/off), since CI
      cannot cover it.

## Release 1.1.0 Done When

Everything in the 1.0.1 checklist still holds, plus:

**Build & tests**
- [ ] Clean build, zero warnings, both CI tiers green.
- [ ] New tests cover every added symbol: `tape_open_ex()` error-cause
      reporting for each documented failure mode it can distinguish, and
      `tape_strerror()` returning a non-NULL, non-empty string for every
      `tape_error_t` value **including** an out-of-range value.
- [ ] Existing 1.0.x tests pass unmodified — proof that 1.1.0 is
      purely additive.

**API**
- [ ] `tape_open()` retains its exact 1.0 signature and behavior; it is
      implemented as a wrapper over `tape_open_ex()`.
- [ ] All new symbols are declared in `include/tape.h` with `@since
      1.1.0` Doxygen tags.
- [ ] `tape_file_config.filename` is `const char *`; the change is
      listed in the CHANGELOG as a source-level tightening.
- [ ] `GET_DRIVER_CONFIG` no longer casts away const.
- [ ] No public symbol removed or changed incompatibly versus 1.0.1.

**Documentation**
- [ ] API documentation is single-sourced in `include/tape.h`; `.c`
      docblocks contain implementation notes only (M8), with no
      duplicated parameter/return descriptions left to diverge.
- [ ] `develop` branch model documented, or the branch deleted (L6).
- [ ] `.clang-tidy` committed with a scope that actually runs, or all
      NOLINT comments removed (L4).

**Release**
- [ ] Version macros read 1/1/0; tag `v1.1.0`; release published with
      assets, as in 1.0.1.

---

# Frozen Decisions

These are settled. An implementer must **not** re-open them; anything
requiring a change here is a new plan revision, not an in-flight call.

- Canonical memory model is `-mc` (compact).
- `TAPE_HOST_BUILD` is removed, not completed.
- CI is two-tier: Open Watcom compile gate (mandatory) + DOSBox-X
  runtime for the file driver only. 86Box stays manual; native host
  builds are out of scope for 1.x.
- H3 is documentation-only in 1.0.1; no motor-off call is added.
- H4 is gate-blocked and may legitimately end with zero code.
- Mode parsing lives in the core; `"wr"` remains invalid; invalid modes
  still fall back to read-only; `open()` keeps its `mode` parameter.
- `stream->error` is reset by the core in `tape_read`/`tape_write` only.
- `file_write()` success is determined by a local status variable, never
  by `bytes_written`.
- Padding failure fails the operation even when all payload bytes were
  written.
- The file driver's 256-byte block/discard semantics are correct; only
  their documentation changes.
- Invalid-mode fallback (R1) and the `TAPE_ERR_TIMEOUT` EOF idiom (R2)
  are preserved throughout 1.x.
- No public API symbol is added in 1.0.1.

# Open Questions

Research tasks, not design decisions. Each has a defined owner action
and a defined effect if unanswered.

1. **INT 15h AH=03h status semantics** — blocks H4 entirely.
   *Source:* IBM PC Technical Reference BIOS listing + 86Box observation.
   *If unanswered:* H4 defers to 1.1.0; no other item is affected.
2. **Does the BIOS turn the cassette motor off at the end of AH=02h/03h?**
   *Source:* same as above. *Effect:* determines the exact wording of
   H3's documentation fix. *If unanswered:* document the behavior as
   "managed by the BIOS; the driver does not issue an explicit motor-off"
   — which is true regardless of the answer — and remove the unsupported
   claims from `tape.h`.
3. **Does Watcom `-za` genuinely accept `__far` in the driver
   translation units?** *Source:* observe the tier-1 CI build.
   *Effect:* wording of L3 only. *If unanswered:* state the flags used
   without asserting strict-ANSI conformance for the drivers.

**Scope discipline.** Nothing in this plan authorises adding public API
symbols in 1.0.1, changing documented behavior beyond the H2 correction,
or altering the library's stdio-like design philosophy. Anything
discovered during implementation that would require those is a new plan
item to be agreed before coding — not an in-flight decision.

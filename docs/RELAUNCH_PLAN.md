# Relaunch Plan

Design document for relaunching this project under a better repository name, with a
clean git history and proper Open Source infrastructure, as a fresh `1.0.0`.

**Status:** design only. No code is modified by this document. No commits are created.

**Revision note (2026-07-26).** This document was substantially revised after an
external review pass. Four decisions from the first draft were reversed:

| Decision | First draft | **This revision** |
|---|---|---|
| Rename `tape_*` / `tape.h` | Rename to `cas_*` / `cassette.h` | **Keep `tape_*` and `tape.h` unchanged** |
| Repository strategy | New repository, archive the old one | **Rename in place, rewrite history** |
| Initial history | 13 commits | **6 commits** |
| `.github/` and CI scope | CODEOWNERS, `.clang-format`, Pages, 5 release assets | **Trimmed to what a solo maintainer will actually use** |

The reasoning for each reversal is recorded inline, in
[§ 3.5](#35-what-the-rename-does-not-touch), [§ 7](#7-repository-strategy-rename-in-place),
[§ 8.2](#82-proposed-initial-history--six-commits) and [§ 6](#6-repository-design).
Nothing in the first draft's diagnosis of the *repository hygiene* problem changed —
that analysis survives intact and is still the core justification for the whole
exercise.

**Scope note:** this document supersedes the release-sequencing part of
`docs/IMPLEMENTATION_PLAN.md`. The split into `1.0.1` / `1.1.0` becomes meaningless
once the history is rewritten and `1.0.0` is re-cut. The *technical content* of that
plan remains fully valid and is folded into the initial import. See
[§ 10](#10-relationship-to-implementation_planmd).

**Evidence basis.** Every factual claim below about the current repository was
verified on 2026-07-26 against the working tree and the GitHub API. Claims that could
not be verified are marked *(unverified)*. Name-availability claims are based on
GitHub search and are a *proxy* for availability, not a guarantee — GitHub search does
not enumerate every repository, and it says nothing about trademarks or about names
reserved on other platforms.

---

## Table of contents

- [1. Audit of the name "dos-tape-lib"](#1-audit-of-the-name-dos-tape-lib)
- [2. Alternative name candidates](#2-alternative-name-candidates)
- [3. Final naming decision](#3-final-naming-decision)
- [4. Namespace policy](#4-namespace-policy)
- [5. Scope review: what should the name describe?](#5-scope-review-what-should-the-name-describe)
- [6. Repository design](#6-repository-design)
- [7. Repository strategy: rename in place](#7-repository-strategy-rename-in-place)
- [8. Clean initial git history](#8-clean-initial-git-history)
- [9. Release 1.0.0](#9-release-100)
- [10. Relationship to IMPLEMENTATION_PLAN.md](#10-relationship-to-implementation_planmd)
- [11. Outsider review](#11-outsider-review)
- [12. Open questions](#12-open-questions)

---

# 1. Audit of the name "dos-tape-lib"

## 1.1 Verified facts about the current project

These constrain the naming decision and are stated first so the analysis is not built
on assumptions:

| Fact | Evidence |
|---|---|
| Public API prefix is `tape_` | `include/tape.h` — `tape_open`, `tape_read`, `tape_write`, `tape_close`, `tape_error`, `tape_motor_on`, `tape_motor_off` |
| Macro prefix is `TAPE_` | `TAPE_SUCCESS`, `TAPE_ERR_*`, `TAPE_VERSION_*`, `TAPE_DATA_BLOCK_SIZE` |
| Public header is `include/tape.h` | single tracked file in `include/` |
| Architecture is core + pluggable drivers | `src/tape.c` + `src/drivers/{ibm5150,file}.c`, vtable in `src/internal.h` |
| The device driver targets the **cassette** port via BIOS INT 15h | `src/drivers/ibm5150.c`; README: "IBM PC 5150 cassette port (BIOS INT 15h)" |
| Built libraries are named per memory model `tape?.lib` | `bin/tapec.lib`, `tapeh.lib`, `tapel.lib`, `tapem.lib`, `tapes.lib` |
| **There is no `install()` rule anywhere in the build** | Only an inert `$<INSTALL_INTERFACE:include>` in `CMakeLists.txt`; no `install(TARGETS)`, no `install(FILES)` |
| **Every translation unit includes the header with quotes** | `#include "tape.h"` in all 8 example/test sources; zero `#include <tape.h>` |
| `tape_`/`TAPE_` occurs **1061 times across 19 tracked files** | Counted 2026-07-26; heaviest: `tape.h` 154, `README.md` 107, `test_error_handling.c` 107, `file.c` 98, `ibm5150.c` 90 |
| Repository has 0 stars, 0 forks, 0 issues, 1 commit | GitHub API |
| `v1.0.0` release exists with 0 assets | GitHub API |
| Repository has 0 topics and no description | GitHub API |

The last four rows are the ones that actually drive the decisions in this document.
The 1061-occurrence count and the absence of any `install()` rule are new evidence
gathered during the review pass, and they are what reversed the API-rename decision.

## 1.2 Clarity

**Verdict: adequate. 6/10.**

A developer reading `dos-tape-lib` parses it correctly as "a library, for DOS, about
tape". That is a genuine strength and should not be dismissed — it is self-describing
in a way `zlib` or `SDL` are not.

The name does bias a reader toward *tape backup* (QIC-40/QIC-80, SCSI DAT, Travan)
rather than the IBM PC cassette port. This is mild SEO friction rather than a naming
failure: a one-line repository description saying "IBM PC 5150 cassette port (BIOS
INT 15h)" resolves it, and that fix is available with or without a rename.

## 1.3 Precision

**Verdict: mediocre. 5/10.**

Two imprecisions, of unequal weight.

**"tape" names the abstraction, not the medium.** This is *correct* for an API — see
[§ 5](#5-scope-review-what-should-the-name-describe) — but as a repository name it is
less informative than "cassette", which is IBM's own term for the connector and the
BIOS service. For a *product name shown to strangers*, the more specific word is
better.

**`dos-` names the wrong layer.** The library does not use DOS services to reach the
device; it uses the **BIOS**, INT 15h. DOS is the host environment the code is
compiled and run under, not the mechanism. The library is *DOS-hosted*, not
*DOS-based*.

Imprecision about the *layer* is the whole of the complaint. Stronger claims that do
not survive scrutiny are listed in [§ 3.3](#33-arguments-considered-and-rejected).

## 1.4 Professionalism

**Verdict: weak. 4/10. This is the strongest remaining objection to the name.**

Look at how respected C libraries are actually constructed:

| Project | Construction | Class |
|---|---|---|
| `zlib` | fused coinage, 4 chars | brand |
| `libpng` | fused `lib` + format | descriptive-fused |
| `SDL` | initialism | brand |
| `FFmpeg` | coinage + domain term | brand |
| `FreeDOS` | adjective + platform, fused | descriptive-fused |
| `libretro` | fused `lib` + concept | descriptive-fused |
| `Open Watcom` | qualifier + heritage name | brand |
| `dos-tape-lib` | **hyphenated three-token description** | **slug** |

Not one uses a hyphenated `-lib` suffix. The established patterns are
fused-`lib`-prefix (`libpng`, `libretro`, `libcurl`, `libsndfile`) or a coined brand
(`zlib`, `SDL`, `SQLite`). A trailing hyphenated `-lib` reads as a *directory name on
someone's hard drive*, not as a product.

Two concrete consequences:

**`-lib` is redundant.** It states the artefact category, which the ecosystem infers
anyway. Naming a library "…-lib" is like naming a program "…-exe".

**It positions the project as personal rather than reusable.** A reusable component
has a name you can say in a sentence: "we use zlib". "We use dos-tape-lib" does not
parse as a product reference.

## 1.5 SEO and discoverability

GitHub search for `dos-tape-lib` returns the repository as the top hit — exact-slug
match works. But that only helps someone who **already knows the name**, which is the
one audience that does not need discovery.

For the audience that matters — searching "IBM PC cassette", "5150 cassette port",
"INT 15h cassette" — the name contributes nothing: it contains neither `cassette`, nor
`IBM`, nor `5150`, nor `BIOS`.

**The dominant factor is not the name.** Verified: the repository has **0 topics and
no description**. The name is carrying 100% of the discovery load unaided. Fixing the
description and topics is a five-minute change that yields more discoverability than
any rename, and it is available whether or not the project is renamed.

## 1.6 Summary scorecard

| Criterion | Score | One-line justification |
|---|---|---|
| Clarity | 6/10 | Parses correctly; biases toward tape backup, but a description fixes that |
| Precision | 5/10 | `dos` names the wrong layer; `tape` is less specific than `cassette` for a product name |
| Professionalism | 4/10 | Hyphenated `-lib` slug; not idiomatic for a C library |
| SEO | 4/10 | Missing every high-value keyword — but topics/description matter far more |
| **Overall** | **~5/10** | A serviceable description; a poor *name* |

**Decision:** a ~5/10 name justifies renaming while the cost is zero — verified 0
stars, 0 forks, 0 issues — but it does so on two arguments, not six. Keeping the
current name and fixing only the metadata remains a defensible choice
([§ 3.4](#34-the-low-cost-alternative)).

---

# 2. Alternative name candidates

Scoring weights: idiomatic construction 30%, precision 25%, SEO 20%, expansion
headroom 15%, availability 10%.

"Collision" = GitHub repository search result on 2026-07-26. `<clear>` means the
search returned no meaningfully-named repository. This is a proxy signal only.

## 2.1 Candidate table

| # | Name | Score | Advantages | Disadvantages | SEO risk | Expansion risk |
|---|---|---|---|---|---|---|
| 1 | **libcassette** | **8.5** | Idiomatic `libpng`/`libretro` construction; "cassette" is IBM's own term for this hardware; OS-neutral; `<clear>` on GitHub | 11 chars; "cassette" alone does not say IBM PC; mild overlap with consumer-audio-cassette searches | Low. Audio-cassette overlap is mild and arguably useful for retro audiences | Low. Every plausible future driver (`.CAS`, `.WAV`, direct hardware, emulator) is a cassette driver |
| 2 | **cass86** | **7.5** | Short, brandable, memorable; `86` sits in the 86Box/PCem naming family; `<clear>` | `86` is ambiguous (x86? 1986? 86Box?); opaque without the description | Medium. Almost no organic search value | Low |
| 3 | **pctape** | **7.0** | Short, fused, pronounceable; `<clear>` | "PC" is the most overloaded token in computing; keeps the tape-backup ambiguity | High. "pc tape" is saturated by backup content | Low |
| 4 | **pccassette** | **6.8** | Precise: platform + device; `<clear>` | Awkward to say; double-c stutter; no `lib` signal | Low | Low |
| 5 | **castape** | **6.3** | Fuses both domain words; `<clear>` | Reads as a typo of "cassette tape"; nobody will type it | Medium. Zero organic search volume | Low |
| 6 | **tape86** | **6.3** | Short, brandable, parallel to `cass86`; `<clear>` | Keeps tape ambiguity *and* adds `86` opacity | Medium | Low |
| 7 | **libpctape** | **6.2** | `lib` prefix + platform + device; `<clear>` | Three tokens; keeps the tape ambiguity | Medium | Low |
| 8 | **cassettelib** | **6.0** | Descriptive and precise | Repeats the trailing-`lib` antipattern this rename exists to fix; collides with several `cassettelibrary` repos | Medium | Low |
| 9 | **libtapeio** | **5.8** | Descriptive, `lib`-prefixed, `<clear>` | Three concepts jammed together; `io` adds nothing | Medium | Low |
| 10 | **tapeio** | **5.5** | Short, clean, `<clear>` | Generic to the point of anonymity; no retro or platform signal | Medium | Low |
| 11 | **libcas** | **5.5** | Short, `lib`-prefixed | `cas` is severely overloaded: Compare-And-Swap, CAS latency, Content-Addressable Storage, Central Authentication Service. Search returns `libcassandra`, `libcasimir` | **High.** Ambiguity is intrinsic | Low |
| 12 | **tapekit** | **5.3** | Short, `<clear>` | "kit" implies tooling/framework, not a C library | Medium | Low |
| 13 | **dostape** | **5.0** | Fused version of the current name; `<clear>` | Fixes only the hyphenation; keeps the wrong-layer `dos` | High. Same corpus collision as today | Medium |
| 14 | **cassette86** | **5.0** | Precise + era; brandable | Collides with an existing `Cassette86/Cassette86` org+repo | Medium. Exact-name conflict harms search | Low |
| 15 | **5150tape** | **4.8** | Precise platform anchor; `<clear>` | Locks to one machine model though the BIOS call exists on later PCs *(exact model coverage unverified)* | Low | **High.** Model-locked |
| 16 | **retrotape** | **4.5** | Signals the audience instantly | "retro" is a marketing adjective, not a description; ages badly; several existing `retrotape` repos | Medium | Medium |
| 17 | **int15tape** | **4.5** | Maximally precise about the mechanism; `<clear>` | Names an *implementation detail of one driver*. The core does not use INT 15h and the file driver never will | Low | **Very high.** Contradicts the architecture |
| 18 | **tapelib** | **4.0** | Direct fused rename | Collides: `pierce27/tapelib`, `IGBIllinois/tapelibrary`. "Tape library" is a term of art for a robotic tape silo — actively misleading | **Very high** | Medium |
| 19 | **ibmcas** | **3.5** | Precise tokens | Leads with a live trademark (§ 3.7); `cas` overloaded; unrelated `IBMCase*` repos in search | High | Medium |
| 20 | **cassio** | **2.5** | Pleasant, brandable | **Reject.** Collides with `CassioML/cassio` (109★) and `cassiopeia` (583★); one letter from the Casio trademark | **Very high** | Low |

## 2.2 Names discarded before scoring

- **`libtape`** — the generic-class problem at maximum strength; near-certain collision in the C ecosystem *(not individually verified)*.
- **`casio`-derived anything** — live trademark, non-negotiable.
- **`PCjr`/model-derived names** — repeat the model-lock defect of #15.

---

# 3. Final naming decision

## 3.1 Recommendation: rename the repository to `libcassette`

**Rename the repository. Do not rename the API.** These are separate decisions and
this document treats them separately.

## 3.2 Why rename — the two arguments that survive scrutiny

**1. `-lib` as a trailing hyphenated token is not idiomatic for a C library.**
This is the strongest argument and it stands on its own. No C library of standing uses
the pattern; the ecosystem uses fused `lib`-prefixes or coined brands. `-lib` states
the artefact category redundantly and reads as inexperience. `libcassette` uses the
same construction as `libpng` and `libretro`.

**2. The repository name should match the product as presented externally.**
The repository name is a *shop sign*, and it should name what the project is for a
stranger: software for the **IBM PC cassette interface**. "cassette" is IBM's own term
for both the connector and the BIOS service. It is the most precise, period-correct
word available, and it is what a prospective user would search for. `dos-`
additionally names the wrong layer — the driver talks to the BIOS, not to DOS.

That is the entire case. It is a real case, and with a zero migration cost it is worth
acting on — but it is a case about **the shop sign, not about the code**.

## 3.3 Arguments considered and rejected

These were weighed and found not to hold. Recorded so they are not re-introduced:

| Withdrawn argument | Why it was wrong |
|---|---|
| "`dos-` forecloses future non-DOS builds, as shown by `TAPE_HOST_BUILD`" | Circular. `IMPLEMENTATION_PLAN.md` recommends deleting that flag as an abstraction with no user. A feature judged dead is not evidence of a live need |
| "Confusion with tape backup is a serious defect" | Overstated. It is mild SEO friction, resolved by one line of repository description |
| "The name is incoherent with the code, so the code must be renamed to match" | Backwards. A repository name and an API prefix serve different audiences and need not be identical — see § 3.5 and § 4 |
| "`tape` over-promises a device class the code cannot honour" | Weak. `tape` describes the *access abstraction*, which the code implements exactly — see § 5 |

## 3.4 The low-cost alternative

**Keeping `dos-tape-lib` and simply setting a good description and topics is a
legitimate option.**

Verified: the repository has 0 topics and no description. Adding them captures the
large majority of the realistic discoverability gain, for roughly 2% of the effort of
a relaunch, and with zero risk. Someone searching "IBM PC cassette" finds the project
through its topics and description, not through its slug.

What renaming adds on top is narrow: an idiomatic name, and a slug that matches the
product. Worth doing **because it is free today and will never be free again** — but
declining it and fixing only the metadata would not be a mistake.

The rename is recommended, not urgent. The repository-hygiene work in
[§ 6.5](#65-repository-layout) is the point of this plan.

## 3.5 What the rename does **not** touch

**The public API is unchanged.**

| Item | Decision |
|---|---|
| Public header `include/tape.h` | **Unchanged** |
| Symbol prefix `tape_` | **Unchanged** |
| Macro prefix `TAPE_` | **Unchanged** |
| Opaque handle `tape_t` | **Unchanged** |
| Include guard `TAPE_H` | **Unchanged** |
| Library artefacts `tapec.lib`, `tapeh.lib`, `tapel.lib`, `tapem.lib`, `tapes.lib` | **Unchanged** |
| CMake target `tape` | **Unchanged** — it names the artefact, which keeps the `tape` identity |
| Repository slug | `dos-tape-lib` → `libcassette` |
| CMake `project()` identifier | `dos_tape_lib` → `libcassette` |
| CMake `project()` `DESCRIPTION` | Replaced with the § 3.8 description |

The `project()` identifier is renamed while the target is not, and this is deliberate
rather than an oversight: `project()` names the *product* and appears in generated
packaging metadata, so it must match the repository; `add_library(tape ...)` names the
*artefact* and must keep producing `tape*.lib`, which is public surface. Leaving
`project(dos_tape_lib)` in place would be the one visible place where the old name
survives with no reason, and a reviewer would rightly ask why.

Renaming the header was considered and rejected. The case for it rested on `tape.h`
colliding in a shared include directory; that cannot occur here — there is no
`install()` rule, every include uses quotes, and DOS/Open Watcom has no global include
directory. Measured cost: **1061 symbol occurrences across 19 files**, many inside prose
where "tape" is the correct English word. Full evidence in
[§ 4](#4-namespace-policy).

## 3.6 Other candidates, if `libcassette` is declined

**`cass86` (7.5)** — the choice if a *brand* is preferred over a *descriptor*. Sits
naturally beside 86Box/PCem/PCjs. Cost: essentially no organic search value, so
discovery depends entirely on topics, description and external links.

**`pctape` (7.0)** — the conservative choice. Short, fused, immediately parseable,
available. Fixes the `-lib` antipattern while keeping the familiar "tape" word.

## 3.7 Trademark note

`IBM`, `PC` (in IBM's historical branding) and `Casio` are live marks. Recommended
posture, consistent with how FreeDOS and 86Box operate:

- Do **not** put `ibm` in the repository name or the library brand.
- **Do** use "IBM PC 5150" freely in *descriptive* prose, topics and documentation —
  nominative descriptive use of a mark to identify compatible hardware is normal
  practice across the retrocomputing ecosystem.

Documentation-hygiene guidance, not legal advice. Candidate 19 (`ibmcas`) is rejected
on this basis among others.

## 3.8 Name / description / topics division of labour

The tension "a brandable name loses keywords" is resolved by not asking the name to do
SEO work:

| Slot | Job | Proposed value |
|---|---|---|
| **Name** | Brand, memorability | `libcassette` |
| **Description** | Keywords + precise scope, one sentence | `ANSI C90 tape I/O library for the IBM PC 5150 cassette port (BIOS INT 15h), with a stdio-like API and pluggable drivers. Open Watcom / MS-DOS.` |
| **Topics** | Faceted discovery | `c`, `c90`, `ansi-c`, `dos`, `msdos`, `ibm-pc`, `ibm-5150`, `cassette`, `tape`, `bios`, `int15h`, `8086`, `open-watcom`, `retrocomputing`, `vintage-computing` |

Note that the description says **"tape I/O library … for the cassette port"** — it
uses both words, in their correct roles. That sentence is the clearest possible
statement of the naming policy in [§ 4](#4-namespace-policy).

---

# 4. Namespace policy

A durable rule for a small C90 library, stated so it does not have to be re-derived.

## 4.1 The policy

1. **One public prefix, one word: `tape_`.** Functions `tape_open`, `tape_read`,
   `tape_write`, `tape_close`, `tape_error`, `tape_motor_on`, `tape_motor_off`.
2. **Macros and enums use `TAPE_`.** `TAPE_SUCCESS`, `TAPE_ERR_*`, `TAPE_VERSION_*`,
   `TAPE_DATA_BLOCK_SIZE`.
3. **Types use `tape_`.** `tape_t`, `tape_error_t`, `tape_type`, `tape_config`.
4. **No public symbol without a prefix.** No exceptions.
5. **The public header is `tape.h`**, guard `TAPE_H`, included as `#include "tape.h"`.
6. **`src/internal.h` is never installed** and its contents are not part of the public
   surface. Any internal symbol that must have external linkage takes the same `tape_`
   prefix; it is kept out of `tape.h`, which is what makes it internal.
7. **Library artefacts keep the memory-model suffix scheme**: `tapes.lib`,
   `tapec.lib`, `tapem.lib`, `tapel.lib`, `tapeh.lib`.

**The project already complies with all seven rules.** This section documents existing
practice; it requires no code change.

## 4.2 Why `tape` is the right word for the API — and `cassette` for the repository

They describe different things, and both are correct in their own slot:

- **`tape` is the abstraction.** A sequential, block-oriented, non-seekable stream
  with a motor. That is precisely what `tape_open`/`tape_read`/`tape_write`/
  `tape_close` models, and it is what a *caller* manipulates. The abstraction is what
  an API should be named after, because it is what the programmer thinks in.
- **`cassette` is the medium.** The physical connector, the BIOS service, the `.CAS`
  format. That is what the project *is about* for someone who has never used it, and
  it is what a *repository name* should say.

A repository named `libcassette` shipping a header named `tape.h` is therefore not an
incoherence. It reads as "the cassette library, whose abstraction is a tape stream" —
the same relationship as ncurses shipping `curses.h`, or libjpeg shipping `jpeglib.h`
with `jpeg_*` symbols *(these precedents are stated from general knowledge and were
not verified in this review)*.

## 4.3 Why the collision risk does not exist here

The case against `tape.h` is that it is generic enough to collide on a shared include
path. Verified against this repository, that cannot happen:

| Check | Result |
|---|---|
| `install(TARGETS …)` or `install(FILES …)` rules | **None.** Only an inert `$<INSTALL_INTERFACE:include>` generator expression |
| Include style in all 8 example/test sources | **`#include "tape.h"`** — quotes, i.e. project-local lookup first |
| `#include <tape.h>` anywhere | **Zero occurrences** |
| Global include directory on the target platform | **Does not exist.** Open Watcom under DOS uses per-project `-I` paths; there is no `/usr/include` equivalent that projects install into |

The header is consumed from the project tree via an explicit include path. There is no
mechanism by which a third-party `tape.h` could shadow it, and no packaging step that
would place it somewhere shared.

The obvious replacement prefix is also worse than what it replaces: `cas_` is severely
overloaded (Compare-And-Swap, CAS latency, Content-Addressable Storage) — the same
reason [§ 2](#2-alternative-name-candidates) rejects `libcas` as a project name.
Trading `tape_open()` for `cas_open()` would be a regression in readability.

## 4.4 Measured cost of the rejected rename

For the record, so the decision is not revisited on a hunch:

| Location | `tape_`/`TAPE_` occurrences |
|---|---|
| `include/tape.h` | 154 |
| `README.md` | 107 |
| `tests/test_error_handling.c` | 107 |
| `src/drivers/file.c` | 98 |
| `src/drivers/ibm5150.c` | 90 |
| `tests/test_read_write.c` | 85 |
| `CONTRIBUTING.md` | 70 |
| `src/tape.c` | 69 |
| `tests/test_eof_detection.c` | 66 |
| `tests/test_open_close.c` | 59 |
| `src/internal.h` | 39 |
| `examples/tape_read.c` | 25 |
| `examples/tape_wrt.c` | 23 |
| `tests/README.md`, `CHANGELOG.md`, `examples/motor.c`, `examples/CMakeLists.txt`, `CMakeLists.txt`, `tests/CMakeLists.txt` | 69 combined |
| **Total across 19 files** | **1061** |

A mechanical `sed` is unsafe: in `README.md`, `CONTRIBUTING.md` and every doc comment,
"tape" appears as ordinary English describing the physical medium, which must **not**
change. Separating identifiers from prose across ~180 documentation occurrences is
manual work with a real error rate — on a project whose entire remaining defect list
is smaller than that.

---

# 5. Scope review: what should the name describe?

## 5.1 Three naming philosophies

| Philosophy | Applied here | Verdict |
|---|---|---|
| **A) Name after the first supported hardware** | `ibm5150lib`, `5150tape` | **Reject.** Breaks as soon as a second driver exists; the architecture is explicitly multi-driver |
| **B) Name after the abstraction** | `tape` — a sequential, block-oriented, non-seekable stream with a motor | **Correct for the API.** This is what the code models and what the caller manipulates |
| **C) Name after the medium / format** | `cassette` — the connector, the BIOS service, `.CAS` | **Correct for the repository.** This is what the project is *about* to a stranger |

The resolution adopted by this plan: **repository in C, API in B.** Both slots get the
word that fits their audience, and no code changes.

## 5.2 Is "cassette I/O library" too restrictive?

**Not for the repository name.** Every realistic future driver is cassette-adjacent: a
`.CAS` image driver, a `.WAV` driver, a direct-to-hardware bit-banging driver
bypassing the BIOS, an emulator passthrough. None is excluded by the word "cassette".

**It would be too restrictive for the API**, which is one more reason the API keeps
`tape_`. If a `.WAV` driver is ever added, `tape_open(tape_device_wav, …)` reads
correctly; `cas_open(cas_device_wav, …)` would be tautological.

**On emulators and real hardware specifically:** these are *environments*, not device
classes. A cassette driver behaves the same whether the BIOS beneath it is real
silicon or 86Box. Neither name constrains this.

## 5.3 Is "tape" a valid abstraction even though every driver is cassette?

**Yes.** The abstraction is defined by the *access model*, not by the medium:
sequential, block-granular, non-seekable, motor-controlled, with no random access and
no directory. That model is what the core implements and it is medium-independent —
which is exactly why the `file` driver can emulate it with 256-byte blocks over an
ordinary DOS file.

Naming an API after its access model is standard practice and ages well. Naming it
after the medium would couple the interface to a hardware detail the core deliberately
does not know about.

## 5.4 The architecture the naming must respect

```
core          tape_open / tape_read / tape_write / tape_close   (device-agnostic, ANSI C90)
  |
  +-- driver: ibm5150   BIOS INT 15h, real hardware or emulator
  +-- driver: file      256-byte-block emulation for testing
  +-- driver: (future)  .CAS image, .WAV, direct hardware, emulator passthrough
```

`src/tape.c` is portable ANSI C90; only the `ibm5150` driver is platform-bound. This
is why `dos-` in the repository name mislabels the majority of the codebase — the
observation stands on the code as it exists, without reference to the deleted
`TAPE_HOST_BUILD` flag.

## 5.5 Explicit non-goal

The README should state the boundary outright:

> `libcassette` targets cassette-class sequential storage on IBM PC-compatible
> hardware. It is **not** a tape-backup library: QIC, Travan, SCSI DAT and
> floppy-controller tape drives are out of scope.

One sentence, and every future "does it support my QIC-80 drive?" issue is
pre-answered. This is exactly the kind of boundary the current README lacks.

---

# 6. Repository design

**Guiding constraint for this section:** every item must be something a solo
maintainer of a small retro C90 library will actually use. `IMPLEMENTATION_PLAN.md`
recommends deleting `TAPE_HOST_BUILD` because it is an abstraction with no real user;
the same standard is applied here to process and infrastructure. Items that fail it
are listed as explicitly omitted rather than silently dropped.

## 6.1 Repository settings

| Setting | Value | Rationale |
|---|---|---|
| Name | `libcassette` | § 3 |
| Description | See § 3.8 | Currently set, but mixes a technical description with marketing ("Perfect for retrocomputing projects…"). **Replaced**, not created |
| Topics | See § 3.8 (15 topics) | Currently 0 — verified |
| Visibility | **Private until step 11**, then public | § 7.4 |
| Website | Link to the release page, **not** a Pages site | § 6.4 |
| Issues | Enabled | |
| Discussions | **Enabled** | Correct venue for "does this work on my machine?"; keeps the issue tracker for defects |
| Wiki | **Disabled** | Docs live in `docs/`, versioned with the code. A wiki forks the documentation and rots |
| Projects | Disabled | Overhead without value at this size |
| Sponsorships | Deferred | § 6.3 |
| Merge button | **Squash only**; disable merge commits and rebase | One PR = one commit keeps `main` bisectable |
| Auto-delete head branches | Enabled | |
| Default branch | `main` | |

## 6.2 Branching model and branch protection

**Trunk-based. `main` only, plus short-lived topic branches.**

The old repository carried both `main` and `develop` (verified). GitFlow should not be
recreated: there is no parallel-release burden to justify a permanent integration
branch, and with one maintainer `develop` is a second name for `main`. Release lines,
if ever needed, are better served by `release/1.x` branches cut **on demand** from a
tag.

**Branch protection on `main` — no approval requirement.** A solo maintainer cannot
approve their own pull request, so an approval rule either blocks every merge or is
bypassed by an admin exception; in both cases it protects nothing and adds friction.

The rule set:

- **Require status checks to pass:** the six contexts that GitHub actually reports:
  `Build (s)`, `Build (m)`, `Build (c)`, `Build (l)`, `Build (h)` and
  `Test under DOSBox-X`. These are job *display names*, which is what the protection
  API matches on — not the job ids `build-watcom` and `test-file-driver`. Requiring
  the ids would block every merge forever, waiting on a status that is never
  reported. `build-watcom` is a five-way matrix, so it contributes five contexts,
  one per memory model. `C90 conformance (advisory)` is deliberately excluded: it is
  `continue-on-error: true`, and requiring an advisory check would contradict the
  reason it is advisory. This is the gate that has real content — it is the CI, not
  the ceremony, that catches mistakes.
- **Require branches to be up to date before merging.**
- **Do not require pull-request approvals.** Revisit if and when a second maintainer
  exists.
- **Block force pushes and branch deletion — but only after the 1.0.0 launch.** The
  initial history rewrite in [§ 7](#7-repository-strategy-rename-in-place) *requires*
  a force push, so protection is enabled as a post-launch step. This ordering is
  deliberate and must not be reversed. See § 7.4 for why this lands after step 11
  rather than before step 10.
- **Include administrators**, since there is no approval requirement left to obstruct
  the maintainer.

## 6.3 `.github/` contents — trimmed

```
.github/
├── ISSUE_TEMPLATE/
│   ├── bug_report.yml          # hardware/emulator, compiler+version, memory model,
│   │                           #   driver, DOS version, repro steps
│   └── config.yml              # blank_issues_enabled: false; links to Discussions
├── PULL_REQUEST_TEMPLATE.md    # checklist: builds under Watcom, tests pass,
│                               #   docs updated, CHANGELOG entry
├── workflows/
│   ├── ci.yml
│   └── release.yml
├── SECURITY.md
└── dependabot.yml              # ecosystem: github-actions ONLY
```

**Deliberately omitted, with reasons:**

| Removed | Why |
|---|---|
| `CODEOWNERS` | `* @jesus966` in a single-maintainer repository auto-assigns reviews to nobody. Pure ceremony |
| `.clang-format` | Nobody will run it, and it would fight the existing hand-written style. A formatter with no user is exactly the abstraction this project deletes elsewhere |
| `driver_request.yml` | A specialised issue template for a community that does not exist yet. Two templates are sufficient; add more if traffic ever justifies it |
| `feature_request.yml` | Folded into Discussions, which is the better venue for "could it do X?" |
| `docs.yml` (Pages deployment) | § 6.4 |
| `FUNDING.yml` | Slightly negative on a project with no track record. Defer indefinitely |

**`SECURITY.md` must be honest rather than boilerplate.** A DOS cassette library has
no meaningful remote attack surface, and a copy-pasted "report vulnerabilities to…"
policy would be theatre. State the real position: the library parses data from an
untrusted external medium, so **buffer-handling defects are in scope**; there is no
security support for the DOS platform itself; give a contact and a realistic response
window.

**`dependabot.yml` covers `github-actions` only.** There is no package manager in a
C90 + Open Watcom project, so no other ecosystem applies. Enabling more would generate
noise and signal cargo-culting.

Root-level community files: `README.md`, `LICENSE` (MIT, retained), `CHANGELOG.md`,
`CONTRIBUTING.md`, `CODE_OF_CONDUCT.md` (Contributor Covenant 2.1).

## 6.4 CI design

Reuses the two-tier strategy already validated in `IMPLEMENTATION_PLAN.md` (H7). The
constraint from that analysis holds and must not be re-litigated: **GitHub Actions
cannot run DOS natively, and neither DOSBox nor DOSBox-X emulates INT 15h cassette
services** — so the `ibm5150` driver has no automatable runtime coverage. Any CI
design claiming otherwise is wrong.

**`ci.yml` — on push and PR**

| Job (id) | Reported context(s) | Runner | Does | Gate |
|---|---|---|---|---|
| `build-watcom` | `Build (s)`, `Build (m)`, `Build (c)`, `Build (l)`, `Build (h)` | ubuntu-latest | Install Open Watcom V2; build all five memory models with `-wx -we` | **Required.** Zero warnings |
| `test-file-driver` | `Test under DOSBox-X` | ubuntu-latest | Run the unit test suite under **DOSBox-X** (not DOSBox) | **Required.** Covers core + file driver only |
| `c90-conformance` | `C90 conformance (advisory)` | ubuntu-latest | Compile the portable core with `gcc -std=c90 -pedantic -Werror` as a *conformance check only*, not a supported build | Advisory |

The middle column is what branch protection must be configured with; the job id in
the first column is not a status context and will never be reported (§ 6.2).

**Removed: `lint-docs`.** A markdown link-checker gating pull requests on a 200-line
README is friction without payoff; no maintainer of a library this size would keep it.
Doxygen warnings are checked during release preparation instead.

**Carry forward the known trap:** DOS `ERRORLEVEL` does not propagate to the
emulator's host exit code. The runner must redirect test output to a file on a mounted
drive and parse it host-side. A job that merely checks DOSBox-X's exit status will
report green on a failing suite.

**`release.yml` — on tag `v*`:** build all five memory models, package the assets in
[§ 6.6](#66-release-assets), and create the GitHub Release with a body drawn from
`CHANGELOG.md`.

**Removed: `docs.yml` and continuous GitHub Pages.** Deploying a generated Doxygen
site on every push, for a public surface of **seven functions**, is disproportionate.
The documentation plan instead is: hand-written `docs/*.md` in the repository (which
GitHub renders directly), plus Doxygen generated locally during release preparation if
an offline HTML bundle is ever wanted. A hand-written `docs/API.md` is more useful to
a reader than a generated site for an API this small (see the layout in
[§ 6.5](#65-repository-layout)). Pages can be added later if the
documentation grows enough to need navigation.

**Explicitly rejected, so they are not proposed again:**

- **86Box in CI** — requires copyrighted IBM ROMs, which cannot be distributed in a
  public workflow. Remains a *manual* pre-release gate.
- **Native host builds as a supported configuration** — this is the removed
  `TAPE_HOST_BUILD`. The `c90-conformance` job is a compile-only check, not a
  supported target, and must be labelled as such wherever it is documented.
- **Real-hardware CI** — no.

## 6.5 Repository layout

```
libcassette/
├── .github/                  # § 6.3
├── include/
│   └── tape.h                # THE public header — name unchanged (§ 4)
├── src/
│   ├── tape.c                # portable core
│   ├── internal.h            # driver contract, not installed
│   └── drivers/
│       ├── ibm5150.c
│       └── file.c
├── examples/
├── tests/
├── docs/
│   ├── API.md                 # hand-written reference for the seven public functions
│   ├── ARCHITECTURE.md        # core/driver split, memory models, block semantics
│   ├── DRIVERS.md             # how to write a driver — the extensibility contract
│   ├── HARDWARE.md            # cassette port, BIOS INT 15h, tested configurations
│   ├── TESTING.md             # DOSBox-X / 86Box / real hardware
│   ├── IMPLEMENTATION_PLAN.md # completed implementation history, retained in full (§ 10)
│   ├── RELAUNCH_PLAN.md       # this document, retained for design traceability
│   └── Doxyfile               # moved here from the repository root (§ 6.4)
├── CMakeLists.txt
├── CHANGELOG.md   CONTRIBUTING.md   CODE_OF_CONDUCT.md   LICENSE   README.md
└── .gitignore  .editorconfig  .gitattributes
```

### What must NOT be tracked

**This is the single largest defect in the current repository and the strongest
justification for the entire relaunch.**

Verified: the repository tracks **200 generated Doxygen HTML/CSS/JS/PNG files under
`docs/`** and **8 build artefacts under `bin/`** (`tapec.lib`, `tapeh.lib`,
`tapel.lib`, `tapem.lib`, `tapes.lib`, `MOTOR.exe`, `TAPEREAD.exe`, `TAPEWRT.exe`) —
208 of roughly 233 tracked files, i.e. **~89% of the repository is generated output.**

Why this is disqualifying rather than merely untidy:

- every documentation regeneration produces a several-hundred-file diff that makes
  review impossible and buries real changes;
- committed binaries cannot be audited by a reviewer and are a supply-chain smell — a
  user cannot verify that `tapec.lib` was built from the adjacent source;
- the clone weight is paid forever by everyone who clones;
- it signals that the maintainer does not distinguish source from output, which is the
  first thing an evaluating maintainer checks.

Removing these files in an ordinary commit would leave them in history forever. They
must be removed by **rewriting** history — see
[§ 7](#7-repository-strategy-rename-in-place).

`.gitignore` must cover, at minimum: `bin/`, `build*/`, `cmake-build-*/`,
`docs/doxygen/`, `.idea/`, `*.lib`, `*.exe`, `*.obj`, `*.o`, `*.err`.
(Verified: `.idea/` and `cmake-build-debug-system/` exist in the working tree and are
correctly untracked today — that part of the current `.gitignore` works.)

**The ignore pattern must match the path Doxygen actually writes to.** Verified in the
current `Doxyfile`: `OUTPUT_DIRECTORY = docs/doxygen` and `HTML_OUTPUT = html`, so the
generated tree is `docs/doxygen/html/`, not `docs/html/`. A pattern written as
`docs/html/` would match nothing and the 200 files would be re-added on the next
documentation run, undoing the entire purge. Ignore `docs/doxygen/` — the whole output
root, which covers `html/` and any future `latex/`.

**Moving the `Doxyfile` into `docs/` does not change how it is invoked.** Doxygen
resolves `INPUT`, `EXAMPLE_PATH` and `OUTPUT_DIRECTORY` relative to the *working
directory*, not to the location of the configuration file. All three are currently
repository-relative (`include/`, `examples/`, `docs/doxygen`), so the command stays
`doxygen docs/Doxyfile` **run from the repository root**. Running it from inside
`docs/` would resolve every path one level too deep and fail. Document the invocation
in `CONTRIBUTING.md`; do not rewrite the paths inside the `Doxyfile`.

Add `.gitattributes`: `* text=auto eol=lf` with `*.bat text eol=crlf`. DOS batch files
genuinely need CRLF, and this is the kind of detail a DOS project is judged on.

## 6.6 Release assets

**Reduced from five assets to one plus the automatic source archives.** Not in git;
produced by `release.yml`:

| Asset | Contents |
|---|---|
| *(automatic)* `Source code (zip/tar.gz)` | Generated by GitHub from the tag. Unpacks to `libcassette-1.0.0/`, derived from the repository slug — no action needed |
| `libcassette-1.0.0-watcom.zip` | All five memory-model libraries + `tape.h` + prebuilt example `.EXE`s + a short `README.TXT` |

**Deliberately omitted:** a separate `-src.zip` (GitHub already provides one), a
separate `-examples.zip` (folded into the Watcom package — a user who wants the
library wants the examples in the same download), a `-docs.zip` (documentation is
readable in the repository), and `SHA256SUMS` (GitHub displays per-asset digests on the
release page; a separate unsigned checksum file adds no verifiable security).

**Every release-facing name derives from the repository slug, not from the API
prefix.** The asset filename, the `README.TXT` inside it, the release title
(`libcassette 1.0.0`) and GitHub's automatic source archive all read `libcassette`;
only the files *inside* the package (`tape.h`, `tape*.lib`) read `tape`. If Q1 resolves
to a name other than `libcassette`, `release.yml` must be updated in the same edit —
derive the filename from `${{ github.event.repository.name }}` rather than hard-coding
it, so the two can never drift.

The Watcom package must be reproducible from a documented command.

Verified: the current `v1.0.0` release has **0 assets**, so a DOS user without Open
Watcom installed has no way to use the library at all. Shipping the Watcom package is
the single most user-facing improvement in this plan.

---

# 7. Repository strategy: rename in place

**Keep the repository; rename it and rewrite its history.** A new repository is not
needed.

## 7.1 Renaming and history rewriting are independent

Purging the 208 generated files requires *rewriting* history, not a new repository.
`git checkout --orphan` followed by a force push makes the old commit unreachable, so
it does not appear in any fresh clone — the same end state a new repository would
give. With 0 forks and 0 stars verified, the force push is risk-free.

Renaming is a separate operation: it changes the slug and *preserves* history, while
the orphan commit destroys history and is indifferent to the slug. Both are applied
here, in the order given in § 7.4.

## 7.2 Why renaming in place is better

| Axis | New repo + archive old | **Rename in place + orphan** |
|---|---|---|
| Generated files purged from history | Yes | **Yes — identical result** |
| Old URL | 404, or an archived dead repository | **GitHub redirects automatically** |
| Two confusing repositories | Yes | **No — one repository** |
| Stars / watchers | Reset to zero | Preserved (currently 0, but the axis exists) |
| Traceability of identity | Lost between two repositories | The redirect *is* the traceability |
| Release history | Old release orphaned in a dead repository | Old release deleted cleanly before re-tagging |
| Effort | Higher | **Lower** |

There is no axis on which the new-repository approach wins. Its only advantage would
be preserving the old repository as a visible artefact — and the plan's explicit
intent is to retire it.

## 7.3 Prerequisites

Three things must be true before step 1 of § 7.4. None is created by the procedure
itself, and each stops it partway through if missing.

| # | Prerequisite | Check | If not satisfied |
|---|---|---|---|
| P1 | **The final repository name is confirmed** (Q1, § 12) | The maintainer has chosen `libcassette`, an alternative from § 3.6, or to keep `dos-tape-lib` | Stop. Step 2 renames the repository, and every badge, clone URL and release-asset filename written afterwards depends on the answer |
| P2 | **Commit and tag signing is configured** | `git config --get user.signingkey` returns a key, and `commit.gpgsign` / `tag.gpgsign` are set | Either configure signing, or record the decision to ship an **annotated but unsigned** tag and drop "signed" from the § 9.1 checklist. Do not discover this at step 8 |
| P3 | **The signing key is registered with GitHub** | The public key appears under GitHub account settings, so commits and the tag display as *Verified* | A locally signed tag that GitHub cannot verify shows no badge, which is the point of signing |

P1 is a one-minute decision. P2 and P3 are one-time account setup that, once done,
apply to every future release.

## 7.4 Recommended sequence

Ordering matters; the numbered steps are dependency-ordered.

Prerequisites P1–P3 above are assumed satisfied.

1. **Back up the current repository locally** — `git clone --mirror`, kept offline
   until the relaunch is verified complete. This is the only rollback path. Capture
   the repository *settings* alongside it (visibility, description, topics, branches,
   tags): a mirror clone preserves refs but not GitHub-side configuration, and any
   untracked working-tree file is outside the mirror entirely.
2. **Rename the repository on GitHub**: `dos-tape-lib` → `libcassette`. GitHub
   installs a permanent redirect from the old URL. Update the local remote URL
   afterwards.
3. **Set the description and topics** (§ 3.8). Independent of everything else and
   immediately beneficial.
4. **Build the new history locally** on an orphan branch:
   ```
   git checkout --orphan relaunch
   git rm -rf --cached .          # start from an empty index
   # stage and commit the six commits of § 8.2
   ```
   Do not push until all six commits exist and the tree builds.
5. **Verify locally** against the *Code*, *Documentation*, *Examples* and *Tests*
   blocks of the [§ 9.1](#91-checklist) checklist, plus `cmake` configure at every
   one of the six commits. The *Infrastructure* block is not verifiable at this
   point — it is completed by steps 6–9 and re-checked at step 10.
6. **Replace `main`:**
   ```
   git branch -M relaunch main
   git push --force origin main
   ```
   Branch protection must not yet be enabled at this point (§ 6.2).
7. **Delete the old `develop` branch** and the old `v1.0.0` tag and release. The tag
   must be deleted both locally and remotely; deleting the GitHub Release does not
   delete the underlying tag.
8. **Re-tag `v1.0.0`** — annotated and signed — on the new history, and publish the
   release with the § 6.6 assets.
9. **Enable branch protection** (§ 6.2). This step moved: see the note below. It
   must run *after* step 11, not before step 10.
10. **Verify the redirect** by visiting the old URL, and confirm that a fresh
    `git clone` produces a tree with no `bin/` and no generated HTML.
11. **Make the repository public** — last, once step 10 has passed.

**Execution order is 1–8, then 10, 11, 9.** Branch protection is not available on
a private repository under a GitHub Free account: both
`PUT /repos/{owner}/{repo}/branches/main/protection` and the newer
`POST /repos/{owner}/{repo}/rulesets` return

```
403 Upgrade to GitHub Pro or make this repository public to enable this feature.
```

Step 9 was originally placed last among the write operations because the history
rewrite in step 6 requires a force push, and protection would block it. That
reasoning still holds. What changed is the decision to keep the repository private
throughout the migration (§ "Visibility: identity first, exposure last"), which was
taken after this sequence was written and makes step 9 unexecutable in place. The
resulting dependency is:

> protection requires public → public requires validation → validation requires the
> release to exist

so protection lands after step 11. The force-push window this leaves open is a few
minutes on a repository with one maintainer and no collaborators, which is a smaller
risk than publishing an unvalidated tree in order to preserve a step number.

**Do not delete the local mirror backup until step 10 passes.**

### Visibility: identity first, exposure last

Verified at execution time: the repository is **private**. It stays private for the
whole of steps 1—10 and is opened in step 11.

The rename, the history rewrite and the verification need no public exposure, and
publishing an intermediate state — renamed but not yet rewritten, or rewritten but
not yet re-tagged — would put a half-finished repository in front of exactly the
audience this plan is trying to reach. Discoverability only starts paying off once
the final tree, README, description and topics are all in place, so there is nothing
to gain from opening earlier and a first impression to lose.

**The identity relaunch happens first; public exposure happens after the final state
is validated.** Steps 2 and 3 still run early because the slug and metadata must be
settled before any README badge or release asset name is written — being private
does not block them.

## 7.5 On re-publishing `1.0.0`

Re-cutting `1.0.0` after deleting the previous tag is acceptable here: the original
release had 0 assets, 0 downloads, and a 31-character body, and there are no
dependents. Nothing that anyone could have depended on is being changed underneath
them.

For the avoidance of doubt, this is the *only* moment at which this is acceptable.
Once the new `1.0.0` is published with assets, the tag is immutable and all subsequent
changes follow SemVer strictly.

---

# 8. Clean initial git history

## 8.1 Principle, and its ethical boundary

Splitting an initial import into logical commits is legitimate: it makes the codebase
reviewable in layers. What is **not** legitimate is fabricating a development
history — backdating commits, inventing authors, or manufacturing a bug-fix narrative
for bugs that were fixed before import.

Two rules follow, and they rule out a finer-grained import:

- **Do not reconstruct a development narrative.** Splitting the import into
  `header` → `core` → `file driver` → `ibm5150 driver` would stage a
  "header-first development" that never happened. Nobody bisects an initial import,
  and no reviewer can assess "core without any drivers" — a state this project never
  had.
- **Group by *reviewable unit* instead.** The library, the tests, the examples, the
  documentation, the infrastructure: each is something a third party might want to
  read on its own.

The build system therefore ships with the code it builds, in one commit — splitting
them would leave `CMakeLists.txt` referencing sources that do not yet exist, and the
tree would not configure.

## 8.2 Proposed initial history — six commits

| # | Commit | Contents | Buildable |
|---|---|---|---|
| 1 | `chore: initialize repository` | `LICENSE`, `.gitignore`, `.gitattributes`, `.editorconfig` | n/a — **no `CMakeLists.txt` yet**, so there is nothing to configure |
| 2 | `feat: tape I/O library with IBM 5150 and file drivers` | `include/tape.h`, `src/tape.c`, `src/internal.h`, `src/drivers/ibm5150.c`, `src/drivers/file.c`, `CMakeLists.txt` (**library target only**) | ✅ Configures and builds, all five memory models |
| 3 | `test: add unit test suite` | `tests/`, `RUNTESTS.BAT`, and the `enable_testing()` / `add_subdirectory(tests)` lines added to `CMakeLists.txt` | ✅ |
| 4 | `docs: add usage examples` | `examples/`, and the `add_subdirectory(examples)` line added to `CMakeLists.txt` | ✅ |
| 5 | `docs: add README, architecture and contributor docs` | `README.md`, `docs/*.md` (including `API.md` and both plan documents), `docs/Doxyfile`, `CONTRIBUTING.md`, `CODE_OF_CONDUCT.md`, `CHANGELOG.md` | ✅ |
| 6 | `ci: add build workflows and issue templates` | `.github/` in full | ✅ |

**Rules:**

- **Every commit leaves the tree buildable.** Commit 2 is the first containing code,
  and it carries the build system with it.
- **A commit never references a directory that arrives later.** The current
  `CMakeLists.txt` calls `add_subdirectory(examples)` and `add_subdirectory(tests)`
  unconditionally; importing it whole in commit 2 would fail to configure until
  commit 4. Each `add_subdirectory` line therefore lands in the same commit as the
  directory it names. This is a mechanical consequence of the buildability rule, not
  a narrative device — and it must be checked by actually configuring each commit.
- **The rule is vacuous at commit 1 by construction.** Commit 1 deliberately contains
  no `CMakeLists.txt`, so `cmake` has nothing to configure and the check is skipped
  rather than passed. Stated so the skip is a decision and not an omission: the build
  system must not be introduced before the sources it lists.
- **The library arrives as one coherent unit**, because that is how it exists.
- **Conventional Commits from commit 1**, so changelog generation stays mechanical.
- The `v1.0.0` tag is applied to commit 6; it is not itself a commit. The first
  draft's separate "chore: release" commit is dropped as empty ceremony.

## 8.3 What must not be carried over

- Any `bin/` artefact
- Any generated Doxygen HTML
- `.idea/`, `cmake-build-*/`
- The old `develop` branch
- The generated README (§ 9.2)

---

# 9. Release 1.0.0

Because the previous release was never meaningfully published (§ 7.5), `1.0.0` must be
*complete* rather than *first*. A 1.0.0 is a compatibility promise; ship nothing in it
that is not intended to be supported.

## 9.1 Checklist

**Status: completed for the 1.0.0 relaunch, 2026-07-26.** Boxes are marked
against what was actually verified. Three items are deliberately left
unchecked rather than quietly dropped — see the notes on them below.

**Code**
- [x] All `Critical` and `High Priority` items from `IMPLEMENTATION_PLAN.md` folded
      into the import (§ 10) — **except H4**, which is gated and ships as documented
      current behaviour if the gate is not satisfied
- [x] Public API unchanged: `tape.h`, `tape_*`, `TAPE_*` (§ 4) — **no rename**
- [x] No occurrence of the old name outside historical prose. It appeared in
      the pre-import tree in nine files: `CMakeLists.txt` (the `project()`
      identifier, § 3.5), `tests/CMakeLists.txt`, `README.md`, `CONTRIBUTING.md`,
      `CHANGELOG.md`, `Doxyfile` (`PROJECT_NAME = "DOS Tape Library"`),
      `RUNTESTS.BAT`, `tests/README.md` and `examples/tape_wrt.c`. All were
      handled during the import: eight were updated, and `tests/README.md` was
      **deleted** rather than updated, its content superseded by `docs/TESTING.md`
      so that testing documentation lives in exactly one place. `release.yml`
      derives asset names from the repository slug (§ 6.6)
- [x] Zero warnings, all five memory models, `-wx -we` — applied to the **library, the
      tests and the examples alike**. The warning level is never lowered to accommodate
      existing warnings; the code is changed instead, without altering test intent
      (verified: the imported tests produced 46 warnings, 43 of them the dead branch of
      `TEST_ASSERT` with a literal condition)
- [x] Memory model documented and consistent across root/examples/tests (the C1 defect),
      via the `TAPE_MEMORY_MODEL` build option
- [x] No dead code, no unreferenced build flags (`TAPE_HOST_BUILD` never imported)
- [x] `TAPE_VERSION_*` macros agree with the tag and `CHANGELOG.md`

**Documentation**
- [x] `README.md` rewritten — see § 9.2
- [x] `API.md`, `ARCHITECTURE.md`, `DRIVERS.md`, `HARDWARE.md`, `TESTING.md` written
- [x] Every public symbol documented; Doxygen runs warning-free locally from
      `docs/Doxyfile`
- [x] Both plan documents present under `docs/` (§ 10). `IMPLEMENTATION_PLAN.md`
      was **retained in full** rather than pruned to open items, as this section
      originally required. The decision was taken during execution: the document
      records the reasoning behind the changes, which is worth more as history
      than a task list would be as a stub. It carries a status banner marking it
      completed implementation history, plus a per-item status table
- [x] Documented limitations: 256-byte block granularity, cassette-only scope, no
      INT 15h emulation in DOSBox-X, the non-goal statement from § 5.5
- [x] `CONTRIBUTING.md` includes the driver-authoring walkthrough
- [x] No documentation statement contradicts the code (the H3-class defects)
- [x] Namespace policy (§ 4.1) recorded in `CONTRIBUTING.md` so contributors follow it

**Examples**
- [x] Build clean; each has a one-paragraph header explaining what it demonstrates
- [x] At least one end-to-end example with real error handling, not just the happy path

**Tests**
- [x] Core + file driver covered
- [ ] Regression tests for every bug fixed pre-import. **Not done.** The fixes
      were folded into the initial import rather than landing as commits against
      a released baseline, so there is no labelled regression test tied to each
      one. The behaviour is covered by the suite generally; the traceability is
      not there
- [x] Edge cases: NULL args, zero-length, partial blocks, error state via
      `tape_error()`
- [ ] Edge case `> 64 KB`. **Not done.** No test exercises a transfer larger
      than a 16-bit count, which is the boundary most likely to break under the
      small and medium memory models
- [x] `RUNTESTS.BAT` reports a machine-parseable result (the ERRORLEVEL trap, § 6.4)

**Infrastructure**
- [x] CI green on `main`
- [x] Description + 15 topics set
- [x] `.github/` templates in place (§ 6.3 — trimmed set only)
- [x] `CHANGELOG.md` in Keep a Changelog format, `1.0.0` dated
- [x] `LICENSE` (MIT) with correct holder and year
- [x] Old `v1.0.0` tag and release deleted before re-tagging (§ 7.4 step 7)
- [x] Annotated `v1.0.0` tag on the new history, signed unless § 7.3 P2 recorded the
      decision to ship unsigned
- [x] Release published with the § 6.6 asset
- [x] Branch protection enabled — **after** the force push, and after the repository
      is made public, with the six reported contexts rather than the job ids
      (§ 6.2, § 7.4)
- [x] **Manual gate:** hardware verification performed — a `tape_write()` /
      `tape_read()` round trip with the data compared, on an original IBM PC 5150
      and under PCem, both against the real cassette BIOS. **Partially satisfied:**
      86Box was not exercised, no failure path was induced, and the result is two
      configurations rather than a matrix. `HARDWARE.md` states the exact scope and
      what remains unverified rather than implying general coverage

## 9.2 README requirements

Verified: the current README is **586 lines** and opens with
`# Welcome to DOS-TAPE-LIB 👋` — the recognisable output of a README generator. Two
problems, both about credibility rather than content:

- experienced developers recognise the generated template instantly, and it reads as
  "scaffolding was run" rather than "this was written";
- 586 lines is a manual, not a landing page. What a visitor needs in the first 30
  seconds is buried.

The new README should be **150–250 lines**, hand-written, structured as: one-sentence
description → status badges (CI, release, license, C90) → what it is / what it is
**not** (§ 5.5) → 15-line working code sample → build in 5 lines → link out to `docs/`
for everything else. Everything in the current 586 lines that survives that cut moves
into `docs/`, where it is more findable, not less.

Drop the decorative emoji-per-heading style. One or two are fine; using them as
section markers throughout reads as informal.

---

# 10. Relationship to `IMPLEMENTATION_PLAN.md`

The relaunch changes the *delivery model* of that plan, not its technical content.

**What is voided:**

- The `Release 1.0.1` / `Release 1.1.0` / `Future 2.0` split. With the history
  rewritten and `1.0.0` re-cut, there is no patch release to make.
- The entire `# SemVer Review of Release 1.0.1` section. Its central worry — that H2
  (mode parsing) changes behaviour for input that currently works — **evaporates**:
  there is no effectively-published API to break, so H2 is simply correct behaviour in
  `1.0.0`.
- The `# Commit Strategy` section, superseded by § 8.2.
- Item **C1** (the `-mh`/`-mc` memory-model mismatch) as a *fix*: the build system is
  written correctly from the start rather than corrected afterwards.

**What remains fully valid and must be folded into the import:**

| Item | Where it lands |
|---|---|
| C2 — `file_write()` masking errors, with its 6-decision normative spec | Commit 2 |
| H1 — error reset semantics, with its 4-decision spec | Commit 2 |
| H2 — mode parsing in the core, with its truth table | Commit 2 |
| H3 — documentation/code contradictions | Commits 2 and 5 |
| H4 — `ibm5150_write()` CF/AH handling | **Still gated.** See below |
| H5–H8 — driver contract, docs, CI | Commits 2, 5, 6 |
| H9 — remove `TAPE_HOST_BUILD` | Never imported (§ 8.3) |
| M1–M8, L1–L8 | Fold in where cheap; defer the rest to a later minor release |
| R1–R11 (rejected) | Remain rejected. Do not revisit |

Note that C2, H1, H2 and H3 now land in a single commit rather than being spread
across four, because the six-commit history imports the library as one unit. The
normative specifications in `IMPLEMENTATION_PLAN.md` are unaffected — they describe
the required behaviour, not the commit boundaries.

**H4 remains blocked.** The relaunch does not resolve the three-condition verification
gate: IBM PC Technical Reference confirmation, real BIOS behaviour, emulator
behaviour. The prohibition on reasoning by analogy with other BIOS services still
stands. If the gate is not satisfied before the tag, ship `1.0.0` with the current
behaviour and **document it as the defined semantics** — an accurate description of a
limitation is a valid 1.0.0; a guess is not.

**Both documents should be retained in the new history**, at `docs/IMPLEMENTATION_PLAN.md`
and `docs/RELAUNCH_PLAN.md` (§ 6.5), so the design reasoning is not lost when the old
history is discarded. They arrive in commit 5 (§ 8.2).

*Executed differently:* this section originally called for
`IMPLEMENTATION_PLAN.md` to be pruned to only what remained open post-import.
It was retained in full instead, with a status banner and a per-item status
table. Pruning would have thrown away the reasoning that justifies each change
while leaving behind a stub that reads as a backlog. See § 9.1.

---

# 11. Outsider review

Simulating a developer landing on the repository cold.

**Does the name inspire confidence?**

`libcassette` — yes. It parses instantly as a C library about cassettes, uses a
construction the visitor has seen on `libpng`/`libcurl`/`libretro`, and is short
enough to say aloud.

`dos-tape-lib` — less so. It reads as a personal repository, and the `-lib` suffix is
the tell. But this is a matter of positioning, not a barrier to adoption: a visitor
who reaches the repository and finds good documentation and working releases will not
be driven away by the slug. The name is worth fixing because it is free to fix, not
because it is doing active damage.

**Does the README look professional?**

Only after the § 9.2 rewrite. A 586-line generated README with an emoji-per-heading
opening actively undermines the code beneath it — and the code is better than its
presentation. This is the largest gap between substance and perception in the project,
and among the cheapest to close.

**Does it look maintainable?**

Under the § 6 design, yes: CI green, real tests, a documented driver contract, a
changelog, releases with usable assets, and no binaries in git.

Under the current repository, no — and one signal dominates: **~89% of tracked files
are generated output** (200 Doxygen files + 8 binaries). An evaluating maintainer
notices that within seconds of opening the file listing, and it undermines everything
else, because a maintainer who commits build output is assumed not to have a
repeatable build. The second signal is a single commit titled "Initial commit", which
conveys no development process at all.

**Would I link it in a retrocomputing list?**

*Current repository:* no. Not because the code is bad — it is genuinely reasonable —
but because it presents as abandoned on arrival: no topics, no description, no CI, a
release with no downloadable artefacts, one commit. A curated list is a
recommendation, and this presentation is not recommendable.

*After this plan:* yes. There is very little tooling for the IBM PC cassette port; a
clean, tested, documented C90 library with a downloadable Watcom package is a genuinely
useful entry.

**First impression, in one line.** Today: *"someone's DOS experiment, published once
and forgotten."* After the relaunch: *"a small, focused, properly maintained
retrocomputing component."* The distance between those two sentences is almost
entirely presentation and repository hygiene — not code, and not the name.

---

# 12. Open questions

Decisions requiring the maintainer, not the implementer. Each has a stated default so
none can block progress.

| # | Question | Options | **Recommended default** |
|---|---|---|---|
| Q1 | Confirm the repository name | `libcassette` / `cass86` / `pctape` / keep `dos-tape-lib` | **`libcassette`** (§ 3.2). Keeping the current name and fixing description+topics remains a valid low-cost choice (§ 3.4) |
| Q2 | Rename the public API? | Rename to `cas_*` / **keep `tape_*`** | **Keep `tape_*`, `TAPE_*`, `tape.h`, `tape_t`, `TAPE_H` unchanged** (§ 4). Decided — no longer open |
| Q3 | Repository strategy | New repo + archive / **rename in place + orphan rewrite** | **Rename in place** (§ 7). Decided — no longer open |
| Q4 | Initial history granularity | 13 commits / **6 commits** | **6 commits** (§ 8.2). Decided — no longer open |
| Q5 | Branch protection | Require approvals / **CI checks only** | **CI checks only; no approval requirement; block force pushes after launch; include administrators** (§ 6.2) |
| Q6 | Is 86Box or real 5150 hardware available for the manual gate? | Yes / no | **Yes, partially.** A write/read round trip was performed on an original IBM PC 5150 and under PCem; 86Box was not exercised and no failure path was induced. `HARDWARE.md` records the exact scope and what remains unverified (§ 9.1) |
| Q7 | H4 verification before tagging? | Verify / ship documented current behaviour | Ship documented behaviour (§ 10) |

**Q2, Q3 and Q4 are recorded as decided** by the review pass and are listed only so
the reversal is visible. Q1 remains genuinely open; Q5–Q7 have defaults that are safe
to apply without further discussion.

**Sequencing:** only **Q1** must be answered before work begins, and it is a
one-minute decision. Because Q2 is resolved in favour of no API change, there is no
longer a blocking architectural decision at the front of the plan — the code is
imported essentially as it stands, with the `IMPLEMENTATION_PLAN.md` fixes applied.

---

*End of relaunch plan. No source file has been modified by this document.*

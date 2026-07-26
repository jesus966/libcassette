# Contributing

Thanks for looking. This is a small library with a frozen public API, so
the most useful contributions are precise ones: a reproducible bug, a
hardware test result, a driver.

## Before you start

- **Hardware reports are the highest-value contribution right now.** No
  release has been verified on real 5150 hardware or on 86Box. See
  [docs/HARDWARE.md](docs/HARDWARE.md).
- **The public API is frozen for 1.x.** No symbol in `include/tape.h` will
  be renamed or removed in a 1.x release. Proposals that change it are
  welcome as Discussions, not as pull requests.
- **Open an issue before a large change.** For anything beyond a bug fix,
  agreement on the approach first saves everyone the review.

## Requirements

- [Open Watcom V2](https://github.com/open-watcom/open-watcom-v2)
- CMake 3.10 or newer
- [DOSBox-X](https://dosbox-x.com/) to run the tests
- Doxygen, only if you are regenerating the API HTML

## Building

```sh
cmake -S . -B build -G "Watcom WMake" \
      -D CMAKE_SYSTEM_NAME=DOS \
      -D CMAKE_SYSTEM_PROCESSOR=I86 \
      -D CMAKE_C_COMPILER=wcl
cmake --build build
```

Three details that are not optional:

- **`CMAKE_C_COMPILER` must be `wcl`, the driver — not `wcc`.** CMake's
  Watcom module passes `-c -cc`, which `wcc` rejects with
  `E1073: Invalid option '-c'`. The build fails immediately if you get this
  wrong.
- **`CMAKE_SYSTEM_NAME=DOS` and `CMAKE_SYSTEM_PROCESSOR=I86` are both
  required.** Without them CMake configures for the host and the build
  produces the wrong thing, or nothing.
- **`WATCOM` must be set and `%WATCOM%\BINNT` (or `binl` on Linux) must be
  on `PATH`**, as the Open Watcom installer arranges.

On Windows:

```powershell
$env:WATCOM = "C:\WATCOM"
$env:PATH   = "C:\WATCOM\BINNT;$env:PATH"
```

## Memory models

Open Watcom compiles for one of five 16-bit memory models, and every
object file carries a marker recording which. The linker refuses to mix
them, and it reports the refusal as an undefined `_big_code_` or
`_small_code_` reference that names none of the files involved.

`libcassette` therefore drives the model from a single CMake cache
option, applied identically to the library, the tests and the examples:

```sh
cmake -S . -B build-l -G "Watcom WMake" \
      -D CMAKE_SYSTEM_NAME=DOS \
      -D CMAKE_SYSTEM_PROCESSOR=I86 \
      -D CMAKE_C_COMPILER=wcl \
      -D TAPE_MEMORY_MODEL=l
```

| Value | Model | Code | Data |
|---|---|---|---|
| `s` | small | near | near |
| `m` | medium | far | near |
| `c` | compact (default) | near | far |
| `l` | large | far | far |
| `h` | huge | far | far, objects may exceed 64 KB |

Three things to know about it:

- **It is a build option, not API.** It does not change `tape_*`, the
  contents of `<tape.h>`, or the behaviour of any function. Nothing in
  the public interface varies with the model.
- **Its purpose is compatibility verification.** The point of supporting
  all five is to prove the library links into whatever model a consumer's
  program already uses. Releases ship a `tape.lib` built for each.
- **Any change to the build must still build in all five.** Check before
  opening a pull request:

```sh
for m in s m c l h; do
  cmake -S . -B "build-$m" -G "Watcom WMake" \
        -D CMAKE_SYSTEM_NAME=DOS -D CMAKE_SYSTEM_PROCESSOR=I86 \
        -D CMAKE_C_COMPILER=wcl -D TAPE_MEMORY_MODEL="$m" || exit 1
  cmake --build "build-$m" || exit 1
done
```

An invalid value fails at configure time rather than producing a
confusing link error later.

## Warnings are errors

The library, the tests **and** the examples all build with `-wx -we`. There
is no relaxed level for test or example code, and the rule is not lowered
to accommodate existing warnings.

If a warning is genuinely wrong, fix the code so the compiler stops being
confused rather than suppressing the diagnostic. The two common cases in
this codebase both have established answers:

- an unused parameter is silenced with `(void)param;`
- an unconditional test outcome uses `TEST_PASS` / `TEST_FAIL`, never
  `TEST_ASSERT(1, ...)` or `TEST_ASSERT(0, ...)`

## Running the tests

See [docs/TESTING.md](docs/TESTING.md). Every change to `src/` needs the
suite to pass; a change to behaviour needs a test that would have failed
before it.

## Documentation

Hand-written documentation lives in `docs/*.md` and is the primary
reference. Doxygen output is not tracked in the repository.

To regenerate the API HTML locally:

```sh
doxygen docs/Doxyfile
```

**Run this from the repository root, not from inside `docs/`.** Doxygen
resolves `INPUT`, `EXAMPLE_PATH` and `OUTPUT_DIRECTORY` relative to the
working directory, not to the location of the configuration file. Output
goes to `docs/doxygen/html/`, which is ignored by git. Do not commit it,
and do not rewrite the paths inside `docs/Doxyfile` to "fix" this.

## Code style

ANSI C90, strictly:

- declarations at the start of a block, before any statement
- `/* */` comments only
- no `//`, no variadic macros, no `long long`, no designated initialisers
- 4-space indent, no tabs
- 79-column limit
- `snake_case` for functions and variables, `UPPER_CASE` for macros
- everything in a driver is `static` except its one `tape_ops` table
- Doxygen comments on every non-trivial function

`.editorconfig` handles the mechanical parts. There is no `.clang-format`:
the style is hand-written and a formatter with no users would fight it.

Public symbols use the `tape_` prefix. That is the API's namespace and it
does not follow the repository name.

## Commits

[Conventional Commits](https://www.conventionalcommits.org/), so the
changelog stays mechanical:

```
feat(drivers): add Tandy 1000 cassette driver
fix(core): reset stream error at the start of each operation
docs(hardware): record 86Box test result
test(eof): cover a partial final block
```

Types in use: `feat`, `fix`, `docs`, `test`, `refactor`, `chore`, `ci`.
Keep one logical change per commit, and keep every commit buildable.

## Pull requests

- Branch from `main`.
- Fill in the template; the checklist is what gets reviewed.
- Update `CHANGELOG.md` under `## [Unreleased]`.
- Update `docs/` if behaviour changed.
- CI must be green. A red build will not be reviewed.

Expect a first response within about a week. This is a single-maintainer
project; a quiet week is not disinterest.

## Adding a driver

[docs/DRIVERS.md](docs/DRIVERS.md) is the full contract, including a
pull-request checklist.

## Code of conduct

[CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) applies to every space this
project uses.

## Contact

Open an issue or a discussion. Please do not email; a public thread helps
the next person with the same question.

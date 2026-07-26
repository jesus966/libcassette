# Testing

## What is covered

The suite exercises the portable core and the `file` driver. It does not,
and cannot, exercise the `ibm5150` driver — see the reason below.

| Executable | Source | Covers |
|---|---|---|
| `TVER.EXE` | `test_version.c` | `tape_version()` and the version macros |
| `TOPEN.EXE` | `test_open_close.c` | Open, close, mode variations, repeated cycles |
| `TRW.EXE` | `test_read_write.c` | Read and write paths, partial transfers |
| `TERR.EXE` | `test_error_handling.c` | Error codes and the per-operation reset |
| `TEOF.EXE` | `test_eof_detection.c` | End-of-data behaviour |

Names are 8.3 because they run under DOS.

Shared state and fixtures live in `tests/test_common.c`, declared in
`tests/test_common.h`. Put helpers there rather than defining them in the
header: a `static` definition in a header is compiled into every test that
includes it, and any test that does not call it fails the build under
`-wx -we`.

## Building the tests

```sh
cmake -S . -B build -G "Watcom WMake" \
      -D CMAKE_SYSTEM_NAME=DOS \
      -D CMAKE_SYSTEM_PROCESSOR=I86 \
      -D CMAKE_C_COMPILER=wcl
cmake --build build
```

The executables land in `build/tests/`. Tests build with the same
`-wx -we` as the library; there is no relaxed warning level for test code.

## Running the tests

The binaries are DOS executables, so they need DOS. Use **DOSBox-X**, not
DOSBox: only DOSBox-X is close enough to a real machine for the rest of the
project's tooling, and the two behave differently under automation.

```
mount c build\tests
c:
RUNTESTS.BAT
```

`RUNTESTS.BAT` runs all five and prints a summary. Each executable also
runs standalone and prints one `[PASS]` or `[FAIL]` line per assertion,
followed by a count.

### The exit-code trap

**DOS `ERRORLEVEL` does not propagate to the emulator's host exit status.**
A CI job that checks whether DOSBox-X exited zero will report green on a
completely failing suite.

The workflow therefore redirects test output to a file on a mounted drive
and parses it on the host. If you touch the CI test job, keep that
property: the gate is the parsed output, never the emulator's exit code.

### The batch-redirection trap

There is a second trap immediately behind the first. **The DOSBox-X shell
cannot redirect the output of a `.BAT` file.** Both of these produce a
`RESULTS.TXT` that exists and is zero bytes, while the suite's output goes
to the screen:

```
RUNTESTS.BAT > RESULTS.TXT
CALL RUNTESTS.BAT > RESULTS.TXT
```

This is worse than an outright failure, because the file *is* created, so
a job that only checks for its existence reports green. Redirecting a
*program* works normally, and `COMMAND.COM` is a program, so the runner is
invoked through a child interpreter:

```
COMMAND /C RUNTESTS.BAT > RESULTS.TXT
```

The child interpreter passes the inherited handle down to each test
executable, and the full transcript reaches the file. Measured against
DOSBox-X 2026.07.02: direct invocation gives 0 bytes and 0 assertions,
this form gives 88 assertions across all five suites.

Because both traps produce a plausible-looking green run, the CI job does
not stop at "some assertion passed". It also requires every one of the
five suites to have reported, and requires `RUNTESTS.BAT` to have reached
its own `ALL TESTS PASSED` banner, which it prints only when all five
executables returned `ERRORLEVEL 0`.

## Why the IBM 5150 driver is not tested here

Neither DOSBox nor DOSBox-X emulates `INT 15h` cassette services. There is
nothing to run the driver against. This is a limitation of the emulators,
not something the test suite can work around, and any CI design claiming to
cover the hardware driver is wrong.

86Box can run an IBM 5150 ROM and would extend that coverage — but it needs
copyrighted IBM ROM images, which cannot be distributed in a public
workflow. Hardware coverage therefore stays a **manual** pre-release gate.

That gate has been performed for 1.0.0: a write/read round trip on an
original IBM PC 5150 and under PCem. It is a manual result on two
configurations, not a regression check, and it did not cover any failure
path. [HARDWARE.md](HARDWARE.md) records the precise scope and the limits
of that claim.

## Adding a test

1. Add `test_<area>.c` in `tests/`.
2. Include `test_common.h` and use the assertion macros.
3. Register the executable in `tests/CMakeLists.txt`, linking
   `test_common.c` alongside your source, with an 8.3-compatible
   `OUTPUT_NAME`.
4. Add it to `RUNTESTS.BAT`.

### Assertion macros

| Macro | Use |
|---|---|
| `TEST_ASSERT(cond, msg)` | A condition that is genuinely evaluated |
| `TEST_ASSERT_EQUAL(exp, act, msg)` | Integer comparison, prints both values |
| `TEST_ASSERT_NOT_NULL(p, msg)` / `TEST_ASSERT_NULL(p, msg)` | Pointer checks |
| `TEST_PASS(msg)` / `TEST_FAIL(msg)` | Record an outcome unconditionally |
| `TEST_SUMMARY()` | Print the totals, once, at the end |

Use `TEST_FAIL` for a fixture that could not be set up — not
`TEST_ASSERT(0, ...)`. A literal condition makes one branch of the macro
provably dead, which the compiler reports as unreachable code and `-we`
turns into a build failure. `TEST_PASS` and `TEST_FAIL` carry the identical
intent without the dead branch.

## Where to test the error contract

The subtlety worth targeting is that a return value equal to `nmemb` can
coexist with a non-`TAPE_SUCCESS` error, because block padding is not
counted in the return value but can still fail the operation. Any change to
`file_write()` or to the core's error reset should come with a test that
pins that behaviour down.

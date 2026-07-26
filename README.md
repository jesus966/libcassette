# libcassette

ANSI C90 tape I/O library for the IBM PC 5150 cassette port, with a
stdio-like API and pluggable drivers.

[![CI](https://github.com/jesus966/libcassette/actions/workflows/ci.yml/badge.svg)](https://github.com/jesus966/libcassette/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/jesus966/libcassette)](https://github.com/jesus966/libcassette/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Standard](https://img.shields.io/badge/standard-ANSI%20C90-blue.svg)](docs/ARCHITECTURE.md)

## What it is

`libcassette` reads and writes data on the IBM PC 5150 cassette port
through the cassette BIOS (`INT 15h`, `AH=00h`–`03h`). It presents seven
functions that behave like `fopen`/`fread`/`fwrite`/`fclose`, so a program
that already knows how to use `stdio` needs almost no new vocabulary.

The library ships two drivers:

| Driver | Device | Purpose |
|---|---|---|
| `tape_device_ibm5150` | IBM PC 5150 cassette port via BIOS `INT 15h` | Real hardware |
| `tape_device_file` | A file on disk | Development and testing without hardware |

The public API is prefixed `tape_`, not `cassette_`: the interface is a
sequential block-oriented tape abstraction, and the cassette port is the
first device that implements it. See
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## What it is not

- **Not a general DOS I/O library.** It does not touch disks, serial ports
  or the file system beyond the test driver.
- **Not a tape *format* library.** It moves blocks; it does not implement
  the IBM BASIC cassette file format, headers or catalogues on top of them.
- **Not a portable host library.** The target is 16-bit real-mode DOS built
  with Open Watcom. A `gcc -std=c90 -pedantic` compile of the portable core
  runs in CI as a *conformance check only*; a native host build is not a
  supported configuration.
- **Hardware coverage is manual and narrow.** The `ibm5150` driver has been
  verified by a write/read round trip on an original IBM PC 5150 and under
  PCem; nothing else is verified, no failure path was exercised, and no
  automated test covers the hardware driver. See
  [docs/HARDWARE.md](docs/HARDWARE.md) for exactly what has and has not
  been tested.

## Example

```c
#include <tape.h>
#include <stdio.h>

int main(void)
{
    tape_config cfg;
    tape_t     *t;
    char        buf[256];

    cfg.ibm5150.tape_delay_ms = 0;

    t = tape_open(tape_device_ibm5150, "r", &cfg);
    if (t == NULL) {
        fprintf(stderr, "no cassette hardware\n");
        return 1;
    }

    if (tape_read(buf, 1, sizeof(buf), t) != sizeof(buf) ||
        tape_error(t) != TAPE_SUCCESS) {
        fprintf(stderr, "read failed: %d\n", (int)tape_error(t));
    }

    tape_close(t);
    return 0;
}
```

Always check `tape_error()`. A full-length return value does not by itself
prove the operation succeeded — see [docs/API.md](docs/API.md).

## Build

Requires [Open Watcom V2](https://github.com/open-watcom/open-watcom-v2)
and CMake 3.10 or newer.

```sh
cmake -S . -B build -G "Watcom WMake" \
      -D CMAKE_SYSTEM_NAME=DOS \
      -D CMAKE_SYSTEM_PROCESSOR=I86 \
      -D CMAKE_C_COMPILER=wcl
cmake --build build
```

`CMAKE_C_COMPILER` must be `wcl` (the driver), not `wcc`. The library,
the tests and the examples all build with `-wx -we`: warnings are errors,
everywhere, with no exceptions.

## Documentation

| Document | Contents |
|---|---|
| [docs/API.md](docs/API.md) | The seven public functions, in full |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Core/driver split, memory models, block semantics |
| [docs/DRIVERS.md](docs/DRIVERS.md) | How to write a driver |
| [docs/HARDWARE.md](docs/HARDWARE.md) | Cassette port, BIOS calls, what is verified |
| [docs/TESTING.md](docs/TESTING.md) | Running the suite under DOSBox-X and 86Box |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Build, style and pull request process |
| [CHANGELOG.md](CHANGELOG.md) | Release history |

## Status

Version 1.0.0. The public API in `include/tape.h` is frozen: no symbol in
it will be renamed or removed within the 1.x series.

## License

MIT. See [LICENSE](LICENSE).

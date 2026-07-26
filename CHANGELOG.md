# Changelog

All notable changes to this project are documented in this file.

The format is based on
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project
adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [1.0.0] - 2026-07-26

First release of `libcassette`.

### Added

- Public API in `include/tape.h`: `tape_version()`, `tape_open()`,
  `tape_read()`, `tape_write()`, `tape_close()`, `tape_error()`,
  `tape_motor_on()`, `tape_motor_off()`.
- `ibm5150` driver — IBM PC 5150 cassette port through the cassette BIOS,
  `INT 15h` functions `AH=00h`–`03h`.
- `file` driver — file-backed emulation, so the core can be developed and
  tested without hardware.
- Unit test suite covering the core and the `file` driver, runnable under
  DOSBox-X.
- Three worked examples: writing, reading, and direct motor control.
- Hand-written documentation: API reference, architecture, driver contract,
  hardware notes, testing guide.
- CI building with Open Watcom V2 and running the suite under DOSBox-X, plus
  a `gcc -std=c90 -pedantic` conformance check of the portable core.
- Release packaging of all five memory models with the public header and
  prebuilt examples.

### Notes on this release

The project was previously published under the name `dos-tape-lib`. That
history has been replaced: it consisted almost entirely of generated
Doxygen HTML and build artefacts, and the earlier `v1.0.0` tag shipped no
release assets and was never meaningfully consumed. `libcassette` 1.0.0 is
the first release intended to be depended upon.

Compared with the code that carried the earlier tag, this release also
contains the following corrections. They are listed for the benefit of
anyone who cloned the previous repository; they are not upgrade notes,
because there is no supported upgrade path from an unreleased tree.

- **Memory model.** The library was built `-mh` (huge) while the tests and
  examples were built `-mc` (compact). Nothing that linked against it could
  build; the link failed with `E2028: _big_code_ is an undefined
  reference`. The library is now `-mc`, matching the rest of the tree.
- **Write errors were masked.** `file_write()` set an error code and then
  unconditionally overwrote it with `TAPE_SUCCESS` whenever the payload
  byte count matched, so a failure while writing block padding was reported
  as success. The status is now assigned once, at the end.
- **Error state accumulated.** `tape_read()` and `tape_write()` never reset
  `stream->error`, so one failure made every subsequent successful
  operation appear to have failed. Both now reset it on entry, as
  documented.
- **Mode strings were not case-insensitive.** `"rW"` and `"Rw"` silently
  opened read-only despite the header documenting case-insensitivity.
  Parsing moved into the core, where it happens exactly once, and now
  accepts all eight documented spellings.
- **Motor documentation was wrong.** `tape.h` stated that closing a stream
  turns the motor off; the driver does not, deliberately. The documentation
  now describes what the code does.
- **Removed the unused `TAPE_HOST_BUILD` guard**, which was never defined
  by any build configuration.

### Known limitations

- The `ibm5150` driver has **not** been verified on real IBM PC 5150
  hardware or on a ROM-accurate emulator. See `docs/HARDWARE.md`.
- Whether `INT 15h AH=03h` reports an actionable write status is
  unconfirmed; the driver does not currently inspect the carry flag or
  `AH` after a write.
- Neither DOSBox nor DOSBox-X emulates `INT 15h` cassette services, so the
  `ibm5150` driver has no automated runtime coverage.
- `tape_open()` accepts unrecognised mode strings and falls back to
  read-only rather than failing.

[Unreleased]: https://github.com/jesus966/libcassette/compare/v1.0.0...HEAD
[1.0.0]: https://github.com/jesus966/libcassette/releases/tag/v1.0.0

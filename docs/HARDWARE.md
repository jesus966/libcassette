# Hardware

## Validation status

**The `ibm5150` driver has been tested on original IBM PC 5150 hardware and
under PCem emulation. Other compatible systems and emulators may require
additional verification.**

In both cases the test was a full round trip against the real cassette BIOS
interface — `tape_write()` to a tape, then `tape_read()` back, with the
returned data checked against what was written. Nothing here goes around
the ROM: the driver issues `INT 15h` `AH=02h`/`AH=03h` and the machine's own
cassette BIOS performs the modulation, so what was exercised is the same
code path an application would use.

| Configuration | Status |
|---|---|
| Core + `file` driver, DOSBox-X | Covered by the automated test suite |
| Core, `gcc -std=c90 -pedantic` | Compile-only conformance check in CI |
| `ibm5150` driver, real IBM PC 5150 | **Verified.** Write/read round trip, data compared |
| `ibm5150` driver, PCem | **Verified.** Write/read round trip, data compared |
| `ibm5150` driver, DOSBox / DOSBox-X | **Not possible.** Neither emulates `INT 15h` cassette services |
| `ibm5150` driver, 86Box | **Not verified** |
| `ibm5150` driver, PC compatibles with a cassette port | **Not verified** |

Read that table for what it says, not for what it suggests. Two
configurations are known to work; the rest is unverified, not "probably
fine". In particular:

- **The failure paths are not covered.** Both tests exercised the success
  path. No read error, no missing hardware and no media defect was
  deliberately induced, so the error mapping in
  `map_ibm5150_ah_response()` remains reasoned-about rather than observed.
  See *Unconfirmed: write status reporting*, below.
- **These are single results, not a matrix.** The 5150 shipped with several
  ROM revisions and worked with a range of tape decks. One machine and one
  emulator passing does not characterise that space.
- **Nothing here is a continuous check.** The verification is manual, so it
  is a statement about the release it was performed on, not a gate that
  will catch a future regression. The automated suite still covers only the
  core and the `file` driver.

If you run the driver on hardware or an emulator not listed as verified,
please open an issue with the result — success or failure. A confirmed
failure report is more valuable to this project right now than a new
feature.

## The cassette port

The IBM PC 5150 has a 5-pin DIN cassette connector driven by the 8255 PPI
and the 8253 timer. Data is recorded as frequency-shift keying: a one bit
is one cycle of roughly 1 kHz, a zero bit one cycle of roughly 2 kHz. The
motor is switched through a relay under software control.

The library does not touch any of this directly. It calls the cassette BIOS
and lets the ROM own the timing, which is the only approach that has a
chance of working across the different 5150 ROM revisions.

## BIOS interface

`INT 15h`, functions `AH=00h` to `AH=03h`:

| `AH` | Function | Used by |
|---|---|---|
| `00h` | Turn cassette motor on | `tape_motor_on()` |
| `01h` | Turn cassette motor off | `tape_motor_off()`, and the open-time hardware probe |
| `02h` | Read blocks | `tape_read()` |
| `03h` | Write blocks | `tape_write()` |

Read (`AH=02h`) takes `ES:BX` as the destination and `CX` as the byte
count, and returns the count actually transferred in `DX`. On failure it
sets the carry flag and puts a status code in `AH`, which
`map_ibm5150_ah_response()` translates into a `tape_error_t`.

`tape_open(tape_device_ibm5150, ...)` probes for hardware by issuing a
motor-off call and failing the open if it does not succeed. A machine
without a cassette port therefore fails at open time rather than producing
mysterious read errors later.

### Motor handling

The driver does **not** turn the motor off after a read or a write, and
`tape_close()` does not either. The BIOS owns motor state for the duration
of `AH=02h`/`AH=03h`, and the driver's own notes record that redundant
on/off cycles are a mechanical wear concern.

Earlier versions of `tape.h` claimed that closing turned the motor off.
That claim was wrong and has been corrected rather than implemented: adding
motor-off calls would change behaviour that the hardware verification above
exercised as it stands. Call `tape_motor_off()` explicitly if your
application needs the guarantee.

### Unconfirmed: write status reporting

`ibm5150_write()` does not inspect the carry flag or `AH` after `AH=03h`.

Four distinct failure classes have to be separated here, and only one of
them is potentially actionable:

1. **Recording defects** — dropouts, bad media, head misalignment. The
   cassette BIOS performs no read-after-write verification, so these are
   *not detectable at all*. `tape.h` already documents that a write error
   is "not applicable to IBM 5150 cassette". Reporting success is correct.
2. **Missing or incompatible hardware** — already handled at open time by
   the probe.
3. **Invalid arguments** — handled by the core before the driver runs.
4. **A BIOS-level status that `AH=03h` genuinely returns** — this is the
   open question. Whether the 5150 cassette BIOS reports anything
   meaningful here is **not confirmed**, and the IBM Technical Reference
   text is not conclusive enough to act on.

The library therefore ships the current behaviour, documented, rather than
a change based on an assumption.

**The hardware verification above does not settle this.** Those tests wrote
a tape and read it back successfully; a successful write says nothing about
what `AH=03h` reports when a write goes wrong. Answering the question needs
a *deliberately induced* failure — a write-protected tape, a disconnected
deck, a stopped transport — and the return values inspected. That has not
been done. If it turns out that a status is reported, handling it will be a
behavioural change with its own release note.

## Timing

`tape_delay_ms` inserts a delay before a read or write, to let a motor
reach speed. The default is 0, because the BIOS already applies its own
motor delay of roughly 500 ms. The maximum accepted value is
`TAPE_DELAY_MAX_MS` (10000); larger values fail the open.

A non-zero delay is most likely to help with a worn transport, and is the
first thing to try if reads fail intermittently on otherwise good media.

## Reporting a hardware result

Please include:

- machine, or emulator and version
- ROM revision, if you know it
- the exact tape deck
- media type and age
- the memory model you linked against
- what you ran, and the full output

Use the bug report template; it asks for these already.

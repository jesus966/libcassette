# Security Policy

## Supported versions

| Version | Supported |
|---|---|
| 1.0.x | Yes |
| Anything published as `dos-tape-lib` | No |

## What is in scope

This is a C90 library for 16-bit MS-DOS. It has no network surface, no
privilege boundary and no sandbox, and it runs on an operating system with
no memory protection. A generic "report vulnerabilities" policy would be
theatre. Here is the real position.

**In scope — please report these:**

- Buffer overflows, out-of-bounds reads or writes, and integer overflow in
  size calculations. The library parses data read from an **untrusted
  external medium**: a cassette or tape image is attacker-controllable, and
  a malformed one must not be able to corrupt a caller's memory. This is
  the genuine attack surface and the reason this policy exists.
- Memory-safety defects reachable from any public function with valid
  arguments.
- Memory leaks or double frees on error paths.
- Any defect that lets a crafted tape image cause behaviour the caller did
  not ask for.

**Out of scope:**

- The absence of memory protection, address-space isolation or privilege
  separation in MS-DOS itself. This cannot be fixed here.
- The absence of authentication or integrity checking on tape data. The
  library moves blocks; it does not claim to authenticate them, and no
  1980s cassette format does.
- Anything requiring physical access to the machine, which is already a
  precondition for using a cassette drive.
- Defects in Open Watcom, DOSBox-X, 86Box or any emulator.

## Reporting

Use
[GitHub's private vulnerability reporting](https://github.com/jesus966/libcassette/security/advisories/new).
Please do not open a public issue for a memory-safety defect until it has a
fix.

Include the driver, the memory model, the compiler version, and — ideally —
a tape image or test program that reproduces it.

## Response

This is a single-maintainer hobby project, and the response window is set
accordingly rather than optimistically:

| Stage | Target |
|---|---|
| Acknowledgement | 7 days |
| Initial assessment | 30 days |
| Fix or a documented decision not to fix | 90 days |

If a report goes unanswered past those windows, disclose publicly. A
maintainer who has gone quiet should not be able to keep a defect quiet
with them.

Credit is given in the release notes unless you prefer otherwise.

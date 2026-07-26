# Architecture

## The shape of the library

```
                include/tape.h          public API, installed
                       |
                src/tape.c              portable core
                       |
                src/internal.h          driver contract, not installed
                   /        \
   src/drivers/ibm5150.c   src/drivers/file.c
```

Three layers, one rule each:

- **`include/tape.h`** declares everything a consumer may use and nothing
  else. `tape_t` is an incomplete type here, so no application can depend
  on the layout of a stream.
- **`src/tape.c`** is the portable core. It validates arguments, parses the
  mode string, resets the error state, and dispatches through a vtable. It
  contains no device knowledge whatsoever.
- **`src/drivers/*.c`** each export one `const struct tape_ops`. A driver
  knows about its device and nothing about the API contract beyond the
  vtable.

## The vtable

```c
struct tape_ops {
    tape_error_t (*open)(tape_t *, const char *mode, const tape_config *);
    size_t       (*read)(tape_t *, void *, size_t, size_t);
    size_t       (*write)(tape_t *, const void *, size_t, size_t);
    tape_error_t (*close)(tape_t *);
    tape_error_t (*motor_on)(tape_t *);
    tape_error_t (*motor_off)(tape_t *);
};
```

Six entries, all mandatory. `error()` is deliberately absent:
`tape_error()` reads `stream->error` directly, so a driver cannot
accidentally invent its own error-reporting policy.

`tape_get_ops()` in `src/tape.c` maps a `tape_type` to a table with a
`switch`. That switch, one `extern` declaration in `internal.h` and one
enumerator in `tape.h` are the complete cost of adding a driver — see
[DRIVERS.md](DRIVERS.md).

## Division of responsibility

Everything below is done by the core, exactly once, and must not be
repeated in a driver:

| Concern | Where | Consequence for drivers |
|---|---|---|
| `stream != NULL` | core | Drivers receive a non-`NULL` stream, always |
| `ptr != NULL`, `size > 0`, `nmemb > 0` | core | Drivers do not re-validate |
| `size * nmemb < 64 KB` | core | Drivers may use `unsigned int` counts |
| Mode string parsing | core | `stream->mode` is read-only input to a driver |
| Access-mode enforcement | core | A read-only stream never reaches a driver's `write()` |
| Per-operation error reset | core | A driver sets `stream->error` on failure only |

The last two rows were previously duplicated in both drivers. Removing the
duplication is what makes the mode string genuinely case-insensitive: one
implementation cannot disagree with another when there is only one.

## Memory model

The library is built for the **compact** model (`-mc`): small code, large
data. This is not a free choice.

Open Watcom emits a memory-model marker into every object file, and the
linker rejects a mixture. The library, the tests and the examples must
therefore agree. They do — all three use `-mc`, and a mismatch fails the
link with `E2028: _big_code_ is an undefined reference` rather than
producing a subtly broken binary. If you change the model, change it in
`CMakeLists.txt`, `tests/CMakeLists.txt` and `examples/CMakeLists.txt` in
the same commit.

Release packages ship all five models so consumers are not forced into
this one; only the in-tree build is fixed.

The IBM 5150 driver uses `__far` pointers explicitly where it must hand a
segment/offset pair to the BIOS, so its correctness does not depend on the
model in use.

## Block semantics

The cassette BIOS moves fixed-size blocks. `TAPE_DATA_BLOCK_SIZE` is 256
bytes, and a transfer that does not end on a block boundary is padded.

Padding is format overhead:

- it is **never** counted in the value returned by `tape_read()` or
  `tape_write()`;
- but it **can** fail the operation, because a short block is not a valid
  block.

This is why the return value and `tape_error()` are independent signals.
The full contract is in [API.md](API.md).

`TAPE_DATA_MAX_SIZE` is `0xFFFF` because a single real-mode transfer cannot
exceed a 64 KB segment. The core enforces it so no driver has to.

## Error model

`stream->error` holds one `tape_error_t`. `tape_read()` and `tape_write()`
reset it to `TAPE_SUCCESS` on entry, after the `NULL` guard and before
validation — so a `NULL` call is side-effect free, while the core's own
`TAPE_ERR_INVALID_PARAM` still lands where it should.

No other public function touches it. In particular `tape_close()` does not,
which keeps a close-then-diagnose sequence meaningful.

There is no error string function and no `errno` equivalent. Seven
enumerators over a seven-function API do not justify a lookup table that
would then have to be translated, versioned and installed.

## What is deliberately absent

- **No native host build.** `TAPE_HOST_BUILD` used to guard the IBM 5150
  driver out of a build that was never configured anywhere. It has been
  removed. The `c90-conformance` CI job compiles the portable core with
  `gcc -std=c90 -pedantic -Werror` as a standards check, not as a supported
  target.
- **No seek, rewind or positioning.** The cassette BIOS offers none, and an
  emulated one in the file driver would be a capability real hardware
  cannot honour.
- **No tape file format.** The library moves blocks. Headers, catalogues
  and the IBM BASIC cassette format belong above it.
- **No dynamic driver registration.** A `switch` in a 16-bit real-mode
  library is smaller, faster and easier to audit than a registry, and the
  driver count is two.

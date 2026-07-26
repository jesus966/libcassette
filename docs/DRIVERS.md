# Writing a driver

A driver teaches `libcassette` about one device. This document is the
contract; `src/drivers/file.c` is the reference implementation, because it
has no hardware dependency and can be read end to end.

## What you must provide

One `const struct tape_ops` with six function pointers. All six are
mandatory — the core does not check for `NULL` entries, and a missing one
is undefined behaviour rather than a diagnosed error.

```c
static const struct tape_ops mydevice_ops = {
    mydevice_open,
    mydevice_read,
    mydevice_write,
    mydevice_close,
    mydevice_motor_on,
    mydevice_motor_off
};
```

If your device has no motor, supply no-ops that return `TAPE_SUCCESS`, as
the file driver does. Returning `TAPE_ERR_NOT_FOUND` would make portable
application code fail on a device that is working correctly.

## Registration

Three edits, in three files:

1. `include/tape.h` — add an enumerator to `tape_type`. **Append it**; do
   not insert, because the numeric values are part of the ABI.
2. `src/internal.h` — `extern const struct tape_ops mydevice_ops;`
3. `src/tape.c` — one `case` in `tape_get_ops()`.

If the device needs configuration, add a struct to `tape.h` and a member to
the `tape_config` union. Adding a union member does not change the size of
`tape_config` unless your struct is the largest, so this is usually
ABI-safe — but check, and say so in the pull request.

Then add the source file to `add_library(tape ...)` in `CMakeLists.txt`.

## What the core guarantees you

Do not re-check any of this. It is checked once, in `src/tape.c`, and
duplicating it is the specific mistake this contract exists to prevent.

**`open()`**

- `stream` is non-`NULL` and allocated.
- `stream->mode` is **already set** from the mode string. Treat it as
  read-only input; do not parse `mode` yourself, and do not overwrite
  `stream->mode`. The `mode` parameter is still passed for reference —
  silence it with `(void)mode;` if you do not use it.
- `stream->error` is `TAPE_SUCCESS` and `stream->private` is `NULL`.

**`read()` / `write()`**

- `stream` is non-`NULL`.
- The access mode has already been enforced. Your `write()` is not called
  on a read-only stream.
- `ptr` is non-`NULL`, `size > 0`, `nmemb > 0`, and `size * nmemb` is below
  `TAPE_DATA_MAX_SIZE`.
- `stream->private` is whatever your `open()` left there.
- `stream->error` has already been reset to `TAPE_SUCCESS`.

**`close()`**

- `stream` is non-`NULL`. It may be called when `stream->private` is
  `NULL`; handle that.

**`motor_on()` / `motor_off()`**

- `stream` is non-`NULL`. Nothing else.

## What you must guarantee in return

- **`open()` returns `TAPE_SUCCESS` or a `TAPE_ERR_*`.** On failure, leave
  `stream->private` as `NULL` — the core frees the stream and returns
  `NULL` to the caller, and it will not call your `close()`.
- **`read()` and `write()` return complete elements**, not bytes. Padding
  and framing are not user payload and must not be counted.
- **Set `stream->error` on failure.** Set it once, at the end, from a local
  status variable. Do not set it early and then overwrite it — that is how
  a real error becomes a silent success.
- **Never clear `stream->error` yourself.** The core owns the reset.
- **`close()` frees `stream->private` and sets it to `NULL`.** It must not
  free `stream`.
- **Allocate nothing that `close()` does not free.**

## Style requirements

The build uses `-wx -we` for the library, the tests and the examples.
Warnings are errors and the rule is not relaxed for new code.

- ANSI C90 only. Declarations at the start of a block, `/* */` comments, no
  `//`, no declarations after statements, no variadic macros.
- 4-space indent, no tabs, 79-column limit. `.editorconfig` enforces the
  mechanical parts.
- All driver symbols `static` except the single `tape_ops` table.
- Doxygen comments on every non-trivial function.

## Testing a driver

A driver that can run without hardware must have unit tests; see
[TESTING.md](TESTING.md). The existing suite runs entirely against
`tape_device_file`, which is why that driver exists.

A driver that needs hardware cannot be covered in CI, and pretending
otherwise is worse than admitting it. Document what you tested it on, and
on what you did not, in [HARDWARE.md](HARDWARE.md).

## Checklist for the pull request

- [ ] Six vtable entries, all non-`NULL`
- [ ] `open()` leaves `stream->private` as `NULL` on every failure path
- [ ] `close()` is safe when `stream->private` is `NULL`
- [ ] No mode-string parsing anywhere in the driver
- [ ] `stream->error` set once, never cleared
- [ ] Builds clean with `-wx -we`
- [ ] Enumerator appended, not inserted
- [ ] `docs/HARDWARE.md` states what was and was not verified
- [ ] `CHANGELOG.md` entry

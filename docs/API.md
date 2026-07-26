# API reference

The complete public surface of `libcassette` is `include/tape.h`: seven
functions, two enumerations, three configuration types and one opaque
handle. Nothing else is installed, and nothing else is supported.

The API is frozen for the 1.x series. No symbol listed here will be
renamed or removed in a 1.x release.

## Types

### `tape_t`

```c
typedef struct tape_stream tape_t;
```

Opaque handle to an open stream. The definition lives in `src/internal.h`
and is deliberately not installed: the layout of the structure is not part
of the ABI and may change in any release.

### `tape_type`

```c
typedef enum {
    tape_device_ibm5150,   /* IBM PC 5150 cassette port, BIOS INT 15h */
    tape_device_file       /* File emulation */
} tape_type;
```

### `tape_error_t`

| Constant | Value | Meaning |
|---|---|---|
| `TAPE_SUCCESS` | `0` | No error |
| `TAPE_ERR_CRC` | `-1` | CRC error in read data |
| `TAPE_ERR_INVALID_DATA` | `-2` | Invalid byte while reading or writing a block |
| `TAPE_ERR_TIMEOUT` | `-3` | Timeout, or end of tape |
| `TAPE_ERR_NOT_FOUND` | `-4` | No usable tape device |
| `TAPE_ERR_INVALID_PARAM` | `-5` | Invalid argument |
| `TAPE_ERR_SYSTEM` | `-6` | System error, such as a failed allocation |

Success is `0` and every error is negative, so `if (tape_error(t) != TAPE_SUCCESS)`
is the idiomatic check.

### Configuration

```c
typedef struct { unsigned int tape_delay_ms; } tape_ibm5150_config;
typedef struct { char *filename; unsigned int tape_delay_ms; } tape_file_config;

typedef union {
    tape_ibm5150_config ibm5150;
    tape_file_config    file;
} tape_config;
```

`tape_config` is a union, so exactly one member is valid and which one is
determined by the `tape_type` passed to `tape_open()`. Filling in the wrong
member is undefined behaviour that the library cannot detect.

`tape_delay_ms` must not exceed `TAPE_DELAY_MAX_MS` (10000). A larger value
makes `tape_open()` fail.

### Constants

| Macro | Value | Meaning |
|---|---|---|
| `TAPE_VERSION_MAJOR` / `_MINOR` / `_PATCH` | `1` / `0` / `0` | Compile-time version |
| `TAPE_VERSION_STRING` | `"1.0.0"` | Compile-time version as text |
| `TAPE_DELAY_MS` | `0` | Default delay |
| `TAPE_DELAY_MAX_MS` | `10000` | Maximum accepted delay |
| `TAPE_DATA_BLOCK_SIZE` | `256` | Cassette block payload size |
| `TAPE_DATA_MAX_SIZE` | `0xFFFF` | Maximum bytes per single call |

## Functions

### `tape_version`

```c
void tape_version(int *major, int *minor, int *patch);
```

Reports the version of the *linked* library, which may differ from the
`TAPE_VERSION_*` macros the caller compiled against. Any pointer may be
`NULL`.

### `tape_open`

```c
tape_t *tape_open(tape_type device, const char *mode, const tape_config *config);
```

Opens a stream. Returns `NULL` on failure; there is no stream to query for
an error code, because there is no stream.

`mode` is case-insensitive and accepts exactly three spellings:

| `mode` | Access |
|---|---|
| `"r"`, `"R"` | Read |
| `"w"`, `"W"` | Write |
| `"rw"`, `"RW"`, `"rW"`, `"Rw"` | Read and write |

Anything else — including `NULL`, `""` and `"wr"` — is accepted and opens
the stream **read-only**. The library does not reject unknown mode strings.
This is deliberate and documented rather than accidental; a future major
version may make it an error.

Mode parsing happens once, in the core. Drivers never parse the string.

`tape_open()` fails and returns `NULL` when the device is unknown, when
allocation fails, when the configuration is invalid, or when the driver
cannot reach its device — for the IBM 5150 driver, that includes the
absence of cassette hardware, which is probed at open time.

### `tape_read`

```c
size_t tape_read(void *ptr, size_t size, size_t nmemb, tape_t *stream);
```

Reads up to `nmemb` elements of `size` bytes into `ptr`. Returns the number
of **complete elements** read, which may be less than `nmemb`.

`size * nmemb` must be below `TAPE_DATA_MAX_SIZE`; DOS real mode cannot
address a larger single transfer.

### `tape_write`

```c
size_t tape_write(const void *ptr, size_t size, size_t nmemb, tape_t *stream);
```

Writes `nmemb` elements of `size` bytes. Returns the number of complete
elements written.

### The error contract

Both `tape_read()` and `tape_write()` reset `stream->error` to
`TAPE_SUCCESS` before doing anything else. Errors therefore do **not**
accumulate: `tape_error()` always describes the most recent read or write,
not the worst one that ever happened on the stream.

`tape_close()`, `tape_error()`, `tape_motor_on()` and `tape_motor_off()` do
not reset it.

**The return value alone does not prove success.** The two indicators are
independent, and all four combinations are reachable:

| Return | `tape_error()` | Meaning |
|---|---|---|
| `nmemb` | `TAPE_SUCCESS` | Complete success |
| `< nmemb` | error | Partial transfer, cause reported |
| `< nmemb` | `TAPE_SUCCESS` | Short transfer with no device error — end of data |
| `nmemb` | error | Every requested byte was transferred, but the operation still failed |

The last row is the one that surprises people. Tape blocks are a fixed
`TAPE_DATA_BLOCK_SIZE` and a short final block is padded. Padding is format
overhead, so it is never counted in the return value — but a block that is
not exactly `TAPE_DATA_BLOCK_SIZE` bytes long is not a valid block, so a
failure while writing padding fails the operation while the payload count
still reads as complete.

Always check `tape_error()`.

### `tape_close`

```c
tape_error_t tape_close(tape_t *stream);
```

Closes the stream and frees everything it owns. The handle is invalid
afterwards. Returns `TAPE_ERR_INVALID_PARAM` if `stream` is `NULL`, so it
is safe to call unconditionally.

Closing does **not** force the motor off. On the IBM 5150 the cassette BIOS
owns motor state across `INT 15h AH=02h/03h`, and the driver does not issue
redundant motor-off calls. Call `tape_motor_off()` explicitly if your
application needs that guarantee.

### `tape_error`

```c
tape_error_t tape_error(tape_t *stream);
```

Returns the error state of the last read or write. Returns
`TAPE_ERR_INVALID_PARAM` for a `NULL` stream. Does not clear the state; the
next read or write does.

### `tape_motor_on` / `tape_motor_off`

```c
tape_error_t tape_motor_on(tape_t *stream);
tape_error_t tape_motor_off(tape_t *stream);
```

Drive the cassette motor directly (`INT 15h AH=00h` / `AH=01h`). On the
file driver both are accepted no-ops that return `TAPE_SUCCESS`, so code
written against the tape abstraction runs unchanged in tests.

`tape_motor_off()` is also how the IBM 5150 driver probes for hardware at
open time.

## Known open question

`ibm5150_write()` does not currently inspect the BIOS carry flag or the
`AH` status byte after `INT 15h AH=03h`. Whether the cassette BIOS reports
anything actionable there has **not been confirmed** against real hardware
or a ROM-accurate emulator. The behaviour documented here is the behaviour
that ships; it is not presented as verified. See
[HARDWARE.md](HARDWARE.md).

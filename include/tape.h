/****************************************************************************
 * @file    tape.h
 * @brief   Tape I/O library for MS-DOS systems
 * @author  Jesus Fernandez Gamito
 * @date    03/02/2026
 * @version 1.0.0
 *
 * @details
 * Provides a stdio-like interface for tape devices on MS-DOS systems.
 * Initial target: IBM PC 5150 cassette port via BIOS INT 15h.
 * Extensible design with drivers (including file emulation).
 *
 * @par Quick Start
 * @code{.c}
 * #include "tape.h"
 *
 * // Read from tape (default config: 0 ms delay)
 * tape_t *t = tape_open(tape_device_ibm5150, "r", NULL);
 * if (!t) {
 *     printf("No cassette hardware found\n");
 *     return 1;
 * }
 *
 * char buffer[256];
 * size_t n = tape_read(buffer, 1, 256, t);
 * if (n < 256 && tape_error(t) != TAPE_ERR_TIMEOUT) {
 *     printf("Read error: %d\n", tape_error(t));
 * }
 *
 * tape_close(t);
 * @endcode
 *
 * @par Configuration Example
 * @code{.c}
 * // Custom tape delay
 * tape_config cfg;
 * cfg.ibm5150.tape_delay_ms = 1000;  // 1 second spin-up
 *
 * tape_t *t = tape_open(tape_device_ibm5150, "rw", &cfg);
 * tape_write(data, 1, len, t);
 * tape_read(buffer, 1, 256, t);
 * tape_close(t);
 * @endcode
 *
 * @par Differences from stdio
 * This library intentionally OMITS some stdio functions:
 *
 * - @b NO @b tape_eof():
 *   Tapes have no known size. "End of tape" is detected by
 *   tape_read() returning 0 with TAPE_ERR_TIMEOUT, not by a
 *   separate function.
 *
 * - @b NO @b tape_clearerr():
 *   Each operation overwrites stream->error. Errors do not
 *   accumulate. Check tape_error() after each operation.
 *
 * - @b NO @b tape_rewind() / tape_seek():
 *   Hardware limitation. Tapes are strictly sequential.
 *   To "rewind", close and reopen the stream.
 *
 * @par Detecting End-of-Data
 * @code{.c}
 * size_t n = tape_read(buffer, 1, 256, t);
 * if (n == 0 && tape_error(t) == TAPE_ERR_TIMEOUT) {
 *     // No more data on tape
 * }
 * @endcode
 *
 * @copyright Copyright (C) 2026 Jesus Fernandez Gamito
 * @copyright Licensed under the MIT License. See LICENSE file.
 *
 ****************************************************************************/
#ifndef TAPE_H
#define TAPE_H
#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>  /* size_t */

/**
 * @defgroup LibraryVersion Library Version
 * @{
 */

/** @brief Major version (breaking changes) */
#define TAPE_VERSION_MAJOR    1
/** @brief Minor version (backwards-compatible features) */
#define TAPE_VERSION_MINOR    0
/** @brief Patch version (backwards-compatible bug fixes) */
#define TAPE_VERSION_PATCH    0
/** @brief Full version string */
#define TAPE_VERSION_STRING   "1.0.0"

/** @} */

/**
 * @enum tape_type
 * @brief Device types supported by the library
 */
typedef enum {
    tape_device_ibm5150,   /**< IBM PC 5150 BIOS cassette (INT 15h) */
    tape_device_file       /**< File emulation for testing */
} tape_type;

/**
 * @enum tape_error_t
 * @brief Error codes returned by tape operations
 */
typedef enum {
    TAPE_SUCCESS           =  0,  /**< No error - operation OK */
    TAPE_ERR_CRC           = -1,  /**< CRC error in read data */
    TAPE_ERR_INVALID_DATA  = -2,  /**< Invalid byte reading block */
    TAPE_ERR_TIMEOUT       = -3,  /**< Timeout / End of tape */
    TAPE_ERR_NOT_FOUND     = -4,  /**< No valid tape drive found */
    TAPE_ERR_INVALID_PARAM = -5,  /**< Invalid parameter passed */
    TAPE_ERR_SYSTEM        = -6   /**< System error (e.g., malloc) */
} tape_error_t;

/**
 * @defgroup Configuration Configuration Constants
 * @{
 */

/** @brief Default motor spin-up delay (milliseconds) */
#define TAPE_DELAY_MS            0
/** @brief Maximum allowed delay value (milliseconds) */
#define TAPE_DELAY_MAX_MS        10000

/** @brief BIOS data block size (bytes) */
#define TAPE_DATA_BLOCK_SIZE     256
/** @brief Maximum data size for 16-bit DOS (bytes) */
#define TAPE_DATA_MAX_SIZE       0xFFFF

/** @} */

/**
 * @struct tape_ibm5150_config
 * @brief Configuration for IBM PC 5150 cassette driver
 */
typedef struct {
    unsigned int tape_delay_ms;     /**< Delay before read/write ops */
} tape_ibm5150_config;

/**
 * @struct tape_file_config
 * @brief Configuration for file emulation driver
 */
typedef struct {
    char  *filename;             /**< Path to tape image file */
    unsigned int tape_delay_ms;  /**< Optional simulated delay (0=none) */
} tape_file_config;

/**
 * @union tape_config
 * @brief Device-specific configuration union
 */
typedef union {
    tape_ibm5150_config ibm5150;  /**< IBM 5150 configuration */
    tape_file_config    file;     /**< File driver configuration */
} tape_config;

/**
 * @typedef tape_t
 * @brief Opaque handle to a tape stream
 */
typedef struct tape_stream tape_t;

/**
 * @brief Get library version at runtime
 *
 * Returns the version of the library that is currently linked. This
 * allows applications to check version compatibility at runtime and
 * handle version mismatches between compile-time headers and runtime
 * library.
 *
 * @param[out] major Pointer to store major version number (ABI-
 *                   breaking changes), may be NULL
 * @param[out] minor Pointer to store minor version number (backwards-
 *                   compatible features), may be NULL
 * @param[out] patch Pointer to store patch version number (backwards-
 *                   compatible bug fixes), may be NULL
 *
 * @note All parameters can be NULL if only some version components
 *       are needed
 * @note Compare with TAPE_VERSION_* macros for compile-time version
 *
 * @par Example
 * @code{.c}
 * int major, minor, patch;
 * tape_version(&major, &minor, &patch);
 * if (major != TAPE_VERSION_MAJOR) {
 *     printf("Version mismatch: compiled with %d.x, running %d.x\n",
 *            TAPE_VERSION_MAJOR, major);
 *     return -1;
 * }
 * @endcode
 *
 * @since 1.0.0
 */
void tape_version(int *major, int *minor, int *patch);

/**
 * @brief Opens a tape device for reading or writing
 *
 * Initializes and opens the specified tape device. The motor is turned
 * on automatically (for real hardware) or the file is opened (for
 * emulation).
 *
 * @param[in] device Type of device to open (tape_device_ibm5150, etc.)
 * @param[in] mode   Access mode:
 *                   - "r" or "R": Read-only (TAPE_MODE_READ)
 *                   - "w" or "W": Write-only (TAPE_MODE_WRITE)
 *                   - "rw" or "RW": Read/write (both modes)
 *                   Case-insensitive. Invalid modes default to read-
 *                   only.
 * @param[in] config Optional pointer to device-specific configuration.
 *                   May be NULL to use driver defaults.
 *
 *                   For tape_device_ibm5150:
 *                   - config->ibm5150.tape_delay_ms: Delay before
 *                     read/write ops (default: 0 ms, max: 10000 ms)
 *
 * @return Pointer to the opened stream on success, NULL on failure.
 *         On NULL return, no error information is available.
 *
 * @note For IBM 5150 hardware: NULL return indicates incompatible
 *       BIOS (no cassette support). This is the only portable way to
 *       detect hardware compatibility at runtime.
 * @note This function is NOT thread-safe. Caller must ensure
 *       exclusive access when opening devices.
 *
 * @par Example
 * @code{.c}
 * // Open with default config (0 ms delay)
 * tape_t *t = tape_open(tape_device_ibm5150, "r", NULL);
 * if (t == NULL) {
 *     printf("Error: Hardware not found or unsupported BIOS\n");
 *     return -1;
 * }
 *
 * // Custom config with validation
 * tape_config cfg;
 * cfg.ibm5150.tape_delay_ms = 1000;  // Must be <= 10000
 * t = tape_open(tape_device_ibm5150, "rw", &cfg);
 * if (t == NULL) {
 *     // Could be: invalid config, out of memory, or hardware error
 *     return -1;
 * }
 * @endcode
 */
tape_t *tape_open(tape_type        device,
                const char        *mode,
                const tape_config *config);

/**
 * @brief Reads data from the tape device
 *
 * Reads up to 'nmemb' elements of 'size' bytes each from the current
 * tape position into the provided buffer.
 *
 * @param[out] ptr    Pointer to destination buffer (at least
 *                    size*nmemb bytes)
 * @param[in]  size   Size of each element to read (must be > 0)
 * @param[in]  nmemb  Number of elements to read (must be > 0)
 * @param[in]  stream Pointer to opened tape stream (must have
 *                    TAPE_MODE_READ)
 *
 * @return Number of complete elements successfully read. May be less
 *         than nmemb in the following cases:
 *         - Timeout while trying to detect a data block or aborted
 *           by user while detecting data block (TAPE_ERR_TIMEOUT)
 *         - Read error occurred while reading block data, or aborted
 *           by user while reading data (TAPE_ERR_INVALID_DATA)
 *         - CRC error detected in data block (TAPE_ERR_CRC)
 *         - Invalid parameters (returns 0, TAPE_ERR_INVALID_PARAM)
 *         - Stream opened in write-only mode (returns 0,
 *           TAPE_ERR_INVALID_PARAM)
 *
 * @note If return value = nmemb, it doesn't guarantee all data is
 *       valid. Check tape_error() for errors like TAPE_ERR_CRC.
 * @note For byte arrays (size=1), return value equals bytes read
 * @note For structured data (size>1), incomplete elements NOT counted
 *       (e.g., reading 5 bytes with size=2 returns 2 complete
 *       elements, not 2.5)
 * @note Maximum read size per call: 65535 bytes on 16-bit DOS
 * @note If a delay is configured, function turns on motor and waits
 *       before reading.
 *
 * @par Example
 * @code{.c}
 * tape_t *t = tape_open(tape_device_ibm5150, "r", NULL);
 * if (t == NULL) {
 *     // Handle error
 *     return;
 * }
 *
 * char buffer[256];
 * size_t n = tape_read(buffer, 1, 256, t);
 * if (tape_error(t) != TAPE_SUCCESS) {
 *     int err = tape_error(t);
 *     // ...
 * }
 * tape_close(stream);
 * @endcode
 */
size_t tape_read(void *ptr, size_t size, size_t nmemb, tape_t *stream);

/**
 * @brief Writes data to the tape device
 *
 * Writes 'nmemb' elements of 'size' bytes each from the provided
 * buffer to the current tape position.
 *
 * @param[in] ptr    Pointer to source buffer containing data to write
 * @param[in] size   Size of each element to write (must be > 0)
 * @param[in] nmemb  Number of elements to write (must be > 0)
 * @param[in] stream Pointer to opened tape stream (must have
 *                   TAPE_MODE_WRITE)
 *
 * @return Number of complete elements successfully written. May be
 *         less than nmemb in the following cases:
 *         - Write error occurred (not applicable to IBM 5150 cassette)
 *         - Invalid parameters (returns 0, TAPE_ERR_INVALID_PARAM)
 *         - Stream opened in read-only mode (returns 0,
 *           TAPE_ERR_INVALID_PARAM)
 *         - Arithmetic overflow (nmemb * size > UINT_MAX on 16-bit
 *           systems)
 *
 * @note Partial writes are valid in certain scenarios (e.g., file
 *       emulation)
 * @note For byte arrays (size=1), return equals bytes written
 * @note For structured data (size>1), incomplete elements NOT counted
 * @note Maximum write size per call: 65535 bytes on 16-bit DOS
 * @note Overwrites data from current tape position (no append mode)
 * @note If delay configured, function turns on motor and waits before
 *       writing.
 *
 * @par Example
 * @code{.c}
 * char data[] = "Hello, tape!";
 * size_t n = tape_write(data, 1, sizeof(data), t);
 * if (n < sizeof(data)) {
 *     int err = tape_error(stream);
 *     // Handle error
 * }
 * @endcode
 */
size_t tape_write(const void *ptr,
                  size_t size,
                  size_t nmemb,
                  tape_t *stream);

/**
 * @brief Closes the tape device and releases resources
 *
 * Closes the tape stream and frees all allocated resources. After this
 * call, the stream pointer becomes invalid and must not be used.
 *
 * @note Closing does @b not force the motor off. On the IBM 5150 the
 *       cassette BIOS owns motor state across INT 15h AH=02h/03h, so
 *       the driver does not issue redundant motor-off calls. Use
 *       tape_motor_off() explicitly if your application needs to
 *       guarantee the motor is stopped.
 *
 * @param[in] stream Pointer to the opened tape stream
 *
 * @return TAPE_SUCCESS if closed successfully,
 *         TAPE_ERR_SYSTEM if not closed successfully,
 *         TAPE_ERR_INVALID_PARAM if stream is NULL.
 *
 * @warning Memory is ALWAYS freed, even on error.
 *          Error codes are informational only. The stream pointer
 *          becomes invalid regardless of return value. Do NOT call
 *          tape_close() twice or attempt to use the stream after
 *          this call.
 *
 * @note Calls free(stream) internally - memory is ALWAYS freed, even
 *       on error
 * @note Must NOT be called twice on the same stream (undefined
 *       behavior)
 * @note Error return indicates cleanup issue, not memory leak
 *
 * @par Example
 * @code{.c}
 * tape_t *t = tape_open(tape_device_ibm5150, "r", NULL);
 * // ... use stream ...
 * if (tape_close(stream) != TAPE_SUCCESS) {
 *     // Stream is STILL invalid - do not reuse
 * }
 * @endcode
 */
tape_error_t tape_close(tape_t *stream);

/**
 * @brief Returns the error code from the last operation
 *
 * Retrieves the error status of the most recent tape operation. Error
 * codes are defined as TAPE_ERR_* constants.
 *
 * @param[in] stream Pointer to the opened tape stream
 *
 * @return TAPE_SUCCESS (0) if no error,
 *         TAPE_ERR_INVALID_PARAM if stream is NULL,
 *         Negative TAPE_ERR_* code otherwise:
 *         - TAPE_ERR_CRC          (-1): Data corruption detected
 *         - TAPE_ERR_INVALID_DATA (-2): Invalid byte reading block
 *         - TAPE_ERR_TIMEOUT      (-3): Timeout trying to read data
 *         - TAPE_ERR_NOT_FOUND    (-4): Hardware not found
 *         - TAPE_ERR_SYSTEM       (-6): System error (malloc, etc.)
 *
 * @note Error is set by tape_read() or tape_write()
 *
 * @par Example
 * @code{.c}
 * size_t n = tape_read(buf, 1, 256, stream);
 * if (tape_error(stream) != TAPE_SUCCESS) {
 *     tape_error_t err = tape_error(stream);
 *     switch (err) {
 *         case TAPE_ERR_CRC:
 *             printf("CRC error\n"); break;
 *         case TAPE_ERR_INVALID_DATA:
 *             printf("Corrupted block!\n"); break;
 *         case TAPE_ERR_TIMEOUT:
 *             printf("No data detected\n"); break;
 *         default:
 *             printf("Error: %d\n", err);
 *     }
 * }
 * @endcode
 */
tape_error_t tape_error(tape_t *stream);

/**
 * @brief Turns on the tape motor (for real hardware)
 *
 * Turns on the tape motor for real hardware devices. For emulated
 * devices, this function has no effect.
 *
 * @param[in] stream Pointer to the opened tape stream
 *
 * @return TAPE_SUCCESS (0) if no error,
 *         TAPE_ERR_INVALID_PARAM if stream is NULL
 *
 * @note Not necessary to call before read/write operations, as they
 *       automatically turn on the motor.
 * @note For emulated devices (e.g., file), this function does nothing.
 * @note The delay configured (if any) is NOT applied by this function.
 *
 * @par Example
 * @code{.c}
 * tape_motor_on(stream);
 * @endcode
 */
tape_error_t tape_motor_on(tape_t *stream);

/**
 * @brief Turns off the tape motor (for real hardware)
 *
 * Turns off the tape motor for real hardware devices. For emulated
 * devices, this function has no effect.
 *
 * @param[in] stream Pointer to the opened tape stream
 *
 * @return TAPE_SUCCESS (0) if no error,
 *         TAPE_ERR_INVALID_PARAM if stream is NULL
 *
 * @note Not necessary to call after read/write operations, as they
 *       automatically turn off the motor.
 * @note For emulated devices (e.g., file), this function does nothing.
 *
 * @par Example
 * @code{.c}
 * tape_motor_off(stream);
 * @endcode
 */
tape_error_t tape_motor_off(tape_t *stream);

#ifdef __cplusplus
}
#endif
#endif

/**************************************************************************
 * @file    tape.c
 * @brief   Core implementation of the tape library public API
 * @author  Jesus Fernandez Gamito
 * @date    03/02/2026
 *
 * @details
 * Main implementation of the public API. Handles driver selection and
 * dispatching to the appropriate operations table.
 *
 * @copyright Copyright (C) 2026 Jesus Fernandez Gamito
 * @copyright Licensed under the MIT License. See LICENSE file.
 *
 **************************************************************************/
#include "internal.h"
#include <stdlib.h>
#include <limits.h>
#include <ctype.h>

/**
 * @brief Get library version at runtime
 *
 * Returns the version of the currently linked library. This allows runtime
 * version checks for compatibility validation between compile-time headers
 * and the actual linked library binary.
 *
 * Parameters and semantics are documented once, on the declaration in
 * include/tape.h. This block records implementation notes only.
 *
 * @note NULL pointers are safely ignored (allows selective queries)
 * @note Version follows semantic versioning (semver.org)
 * @note Compare returned values with TAPE_VERSION_* macros for mismatch
 *       detection
 *
 * Example
 * -------
 * int major, minor, patch;
 * tape_version(&major, &minor, &patch);
 * if (major != TAPE_VERSION_MAJOR) {
 *     fprintf(stderr, "ERROR: Library version mismatch\n");
 *     fprintf(stderr, "  Compiled with: %d.%d.%d\n",
 *             TAPE_VERSION_MAJOR, TAPE_VERSION_MINOR,
 *             TAPE_VERSION_PATCH);
 *     fprintf(stderr, "  Running with:  %d.%d.%d\n",
 *             major, minor, patch);
 *     exit(1);
 * }
 *
 * @since 1.0.0
 */
void tape_version(int *major, int *minor, int *patch)
{
    if (major != NULL) {
        *major = TAPE_VERSION_MAJOR;
    }
    if (minor != NULL) {
        *minor = TAPE_VERSION_MINOR;
    }
    if (patch != NULL) {
        *patch = TAPE_VERSION_PATCH;
    }
}

/**
 * @brief Returns the operations table for the requested device
 *
 * Internal function that maps tape_type enum values to their
 * corresponding driver implementation. Each driver exports a const
 * tape_ops structure (e.g., ibm5150_ops) that contains function
 * pointers for all operations.
 *
 * @param[in] device Device identifier (tape_device_ibm5150, etc.)
 *
 * @return Pointer to the driver's operations table on success,
 *         NULL if device is unsupported or invalid
 *
 * @note This function is called internally by tape_open()
 * @note Adding a new driver requires:
 *       1. Implement tape_ops structure in driver file
 *       2. Add extern declaration in internal.h
 *       3. Add case to this switch statement
 * @note NULL return causes tape_open() to fail immediately
 */
const struct tape_ops * tape_get_ops(tape_type device) {
    switch (device) {
        case tape_device_ibm5150:
            return &ibm5150_ops;
        case tape_device_file:
            return &file_ops;
        /* Add more cases for future drivers */
        default:
            return NULL;
    }
}

/**
 * @internal
 * @brief Parses a mode string into TAPE_MODE_* flags
 *
 * Single point of truth for mode parsing. Case-insensitive, as documented
 * in tape.h. Accepted spellings, in any letter case:
 *
 *   "r"  -> TAPE_MODE_READ
 *   "w"  -> TAPE_MODE_WRITE
 *   "rw" -> TAPE_MODE_READ | TAPE_MODE_WRITE
 *
 * Anything else, including NULL and the empty string, falls back to
 * TAPE_MODE_READ. Note that "wr" is deliberately NOT accepted: it was
 * never accepted before this change, and treating it as invalid preserves
 * the documented set of mode strings exactly.
 *
 * @param[in] mode Mode string, may be NULL
 * @return Combination of TAPE_MODE_* flags, never zero
 */
static int tape_parse_mode(const char *mode)
{
    int c0;
    int c1;

    if (mode == NULL || mode[0] == '\0') {
        return TAPE_MODE_READ;
    }

    c0 = tolower((unsigned char)mode[0]);
    c1 = tolower((unsigned char)mode[1]);

    if (c0 == 'r' && c1 == '\0') {
        return TAPE_MODE_READ;
    }
    if (c0 == 'w' && c1 == '\0') {
        return TAPE_MODE_WRITE;
    }
    if (c0 == 'r' && c1 == 'w' && mode[2] == '\0') {
        return TAPE_MODE_READ | TAPE_MODE_WRITE;
    }

    return TAPE_MODE_READ;
}

/**
 * @internal
 * @brief Opens a tape device for reading or writing
 *
 * @details
 * 1. Maps device type to driver (tape_get_ops)
 * 2. Allocates tape_t structure
 * 3. Calls driver's open() to initialize hardware
 *
 * @par Error Handling
 * Returns NULL if:
 * 1. Unsupported device type (tape_get_ops() returns NULL)
 * 2. Out of memory (malloc() fails)
 * 3. Driver open() fails (hardware error, invalid config, etc.)
 *
 * On driver open() failure, the allocated tape_t structure is freed
 * automatically. Caller does NOT need to call tape_close() on NULL
 * return.
 *
 * @par Memory Management
 * - Caller is responsible for calling tape_close() on successful
 *   return
 * - stream->private is allocated by the driver's open() function
 * - On error, driver must NOT allocate stream->private (or must free
 *   it)
 */
tape_t *
tape_open(tape_type device, const char *mode, const tape_config *config) {
    const struct tape_ops *ops;
    tape_t                *stream;

    ops = tape_get_ops(device);
    if (ops == NULL) {
        return NULL;
    }

    stream = malloc(sizeof(tape_t));
    if (stream == NULL) {
        return NULL;
    }

    stream->ops     = ops;
    stream->mode    = tape_parse_mode(mode);
    stream->error   = TAPE_SUCCESS;
    stream->private = NULL;

    if (ops->open(stream, mode, config) != 0) {
        free(stream);
        return NULL;
    }

    return stream;
}

/**
 * @internal
 * @brief Reads data from the tape device (internal implementation)
 */
size_t
tape_read(void *ptr, size_t size, size_t nmemb, tape_t *stream)
{
    if (stream == NULL || stream->ops->read == NULL) {
        return 0;
    }

    /* Per-operation reset: tape.h promises that each operation
       overwrites stream->error and that errors do not accumulate.
       Placed after the NULL guard so NULL calls stay side-effect
       free, and before validation so the core's own
       TAPE_ERR_INVALID_PARAM assignments below still land. */
    stream->error = TAPE_SUCCESS;

    if (!(stream->mode & TAPE_MODE_READ)) {
        stream->error = TAPE_ERR_INVALID_PARAM;
        return 0;
    }

    if (size == 0 || nmemb == 0 || ptr == NULL) {
        stream->error = TAPE_ERR_INVALID_PARAM;
        return 0;
    }

    if (nmemb > UINT_MAX / size) {
        stream->error = TAPE_ERR_INVALID_PARAM;
        return 0;
    }

    return stream->ops->read(stream, ptr, size, nmemb);
}

/**
 * @internal
 * @brief Writes data to the tape device (internal implementation)
 */
size_t
tape_write(const void *ptr, size_t size, size_t nmemb, tape_t *stream)
{
    if (stream == NULL || stream->ops->write == NULL) {
        return 0;
    }

    /* Per-operation reset: see tape_read() above. */
    stream->error = TAPE_SUCCESS;

    if (!(stream->mode & TAPE_MODE_WRITE)) {
        stream->error = TAPE_ERR_INVALID_PARAM;
        return 0;
    }

    if (size == 0 || nmemb == 0 || ptr == NULL) {
        stream->error = TAPE_ERR_INVALID_PARAM;
        return 0;
    }

    if (nmemb > UINT_MAX / size) {
        stream->error = TAPE_ERR_INVALID_PARAM;
        return 0;
    }

    return stream->ops->write(stream, ptr, size, nmemb);
}

/**
 * @internal
 * @brief Closes the tape stream (internal implementation)
 */
tape_error_t
tape_close(tape_t *stream)
{
    tape_error_t ret = TAPE_SUCCESS;

    if (stream == NULL) {
        return TAPE_ERR_INVALID_PARAM;
    }

    if (stream->ops->close) {
        ret = stream->ops->close(stream);
    }

    free(stream);
    return ret;
}

/**
 * @internal
 * @brief Returns the error code from the last operation (internal)
 */
tape_error_t tape_error(tape_t *stream) {
    if (stream == NULL) {
        return TAPE_ERR_INVALID_PARAM;
    }
    return stream->error;
}

/**
 * @internal
 * @brief Turns on the tape motor (internal implementation)
 */
tape_error_t tape_motor_on(tape_t *stream) {
    if (stream == NULL) {
        return TAPE_ERR_INVALID_PARAM;
    }

	if (stream->ops->motor_on == NULL) return TAPE_SUCCESS;

    return stream->ops->motor_on(stream);

}


/**
 * @internal
 * @brief Turns off the tape motor (internal implementation)
 */
tape_error_t tape_motor_off(tape_t *stream) {
    if (stream == NULL) {
        return TAPE_ERR_INVALID_PARAM;
    }

	if (stream->ops->motor_off == NULL) return TAPE_SUCCESS;

    return stream->ops->motor_off(stream);

}

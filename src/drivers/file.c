/**************************************************************************
 * @file    file.c
 * @brief   File emulation driver for tape operations
 * @author  Jesus Fernandez Gamito
 * @date    03/02/2026
 *
 * @details
 * Driver that simulates a tape using a standard system file.
 * Compatible with any DOS system, without specific hardware.
 *
 * @par Tape Format
 * - Emulates linear tape with fixed 256-byte blocks
 *   (fills incomplete blocks with last byte, no headers/metadata)
 * - Sequential access only (no random access in public API)
 * - File position simulates tape head position
 * - EOF simulates end of tape
 *
 * @par Differences from IBM5150 Driver
 * - No CRC validation (use TAPE_ERR_INVALID_DATA for I/O errors)
 * - Supports implicit rewind (reopen file or use fseek internally)
 * - No motor wear or power consumption
 * - Unlimited tape length (disk space permitting)
 *
 * @par Memory Model Considerations
 * @b CRITICAL: This driver does NOT use __far pointers
 *
 * Unlike ibm5150.c (which requires __far for BIOS INT 15h ES:BX
 * addressing) file.c uses standard C library functions
 * (fopen/fread/fwrite) that expect pointers in the default data
 * segment:
 *
 * | Memory Model | Pointer Type | fread() Behavior             |
 * |--------------|--------------|------------------------------|
 * | Small (-ms)  | near         | ptr in DS (16-bit offset)    |
 * | Large (-ml)  | far          | ptr in any segment           |
 * | Compact (-mc)| far (data)   | ptr in any segment           |
 *
 * @b DO @b NOT add __far qualifiers to ptr parameters in this driver:
 *
 * @par WRONG:
 * @code{.c}
 * static size_t file_read(tape_t *stream, void __far *ptr, ...) {
 *     // fread() expects near pointer in small model!
 *     fread(ptr, ...);  // Undefined behavior if ptr is far
 * }
 * @endcode
 *
 * @par CORRECT (current implementation):
 * @code{.c}
 * static size_t file_read(tape_t *stream, void *ptr, ...) {
 *     // Compiler chooses correct pointer type based on -ms/-ml
 *     fread(ptr, ...);  // Always safe
 * }
 * @endcode
 *
 * @par Why ibm5150.c is different:
 * BIOS INT 15h requires explicit segment:offset (ES:BX) addressing,
 * which needs FP_SEG/FP_OFF macros and __far pointers. The C runtime
 * library (fread/fwrite) has NO such requirement.
 *
 * @see ibm5150.c For __far pointer usage
 * @see CMakeLists.txt -ms (small model) is the default
 * @see Watcom C documentation "Pointer Types" chapter
 *
 * @copyright Copyright (C) 2026 Jesus Fernandez Gamito
 * @copyright Licensed under the MIT License. See LICENSE file.
 *
 ****************************************************************************/
#include "internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <dos.h>

typedef struct {
    FILE *fp;                    /* File pointer */
    tape_file_config config;     /* Configuration copy */
} file_private;

static tape_error_t file_open(tape_t *stream, const char *mode,
                              const tape_config *config);
static size_t file_read(tape_t *stream, void *ptr, size_t size,
                        size_t nmemb);
static size_t file_write(tape_t *stream, const void *ptr,
                         size_t size, size_t nmemb);
static tape_error_t file_close(tape_t *stream);
static tape_error_t file_motor_on(tape_t *stream);
static tape_error_t file_motor_off(tape_t *stream);

const struct tape_ops file_ops = {
    file_open,
    file_read,
    file_write,
    file_close,
    file_motor_on,
    file_motor_off
};

/**
 * @brief Does nothing (file emulation has no motor)
 *
 * @param[in] stream Pointer to tape stream structure (allocated by
 *                   tape_open)
 *
 * @return TAPE_SUCCESS always
 *
 * @note File emulation does not have a motor, so this is a no-op.
 */
static tape_error_t file_motor_on(tape_t *stream) {
    (void)stream;  /* Unused */
    return TAPE_SUCCESS;
}

/**
 * @brief Does nothing (file emulation has no motor)
 *
 * @param[in] stream Pointer to tape stream structure (allocated by
 *                   tape_open)
 *
 * @return TAPE_SUCCESS always
 *
 * @note File emulation does not have a motor, so this is a no-op.
 */
static tape_error_t file_motor_off(tape_t *stream) {
    (void)stream;  /* Unused */
    return TAPE_SUCCESS;
}

/**
 * @brief Opens a file for tape emulation
 *
 * Allocates driver private data, and opens the specified file using
 * fopen(). Supports read, write, and read/write modes with proper
 * file mode translation.
 *
 * @param[in] stream Pointer to tape stream (allocated by tape_open)
 * @param[in] mode   Access mode: "r"/"R" (read), "w"/"W" (write),
 *                   "rw"/"RW"
 * @param[in] config Required configuration (config->file.filename
 *                   must be non-NULL)
 *
 * @return TAPE_SUCCESS on successful open,
 *         TAPE_ERR_SYSTEM if malloc() fails,
 *         TAPE_ERR_INVALID_PARAM if config is NULL or filename is
 *         NULL, TAPE_ERR_NOT_FOUND if fopen() fails (file doesn't
 *         exist, no permissions, invalid path, etc.)
 *
 * @par File Mode Translation
 * | mode string | fopen mode | stream->mode                    |
 * |-------------|------------|---------------------------------|
 * | "r" / "R"   | "rb"       | TAPE_MODE_READ                  |
 * | "w" / "W"   | "wb"       | TAPE_MODE_WRITE                 |
 * | "rw" / "RW" | "r+b"      | TAPE_MODE_READ|TAPE_MODE_WRITE  |
 * | (other)     | "rb"       | TAPE_MODE_READ (fallback)       |
 *
 * @par Memory Management
 * - On failure AFTER malloc(), frees all allocated memory
 * - stream->private is ONLY assigned if fopen() succeeds
 * - On error, stream->private remains NULL (safe for tape_close)
 *
 * @par Configuration Validation
 * - Matches ibm5150.c behavior (fail early, don't truncate)
 *
 * @note Filename is copied (caller can free original after tape_open)
 * @note Binary mode ("b") is mandatory for portable tape emulation
 *
 * @par Example
 * @code{.c}
 * tape_config cfg;
 * cfg.file.filename = "tape.dat";
 * cfg.file.tape_delay_ms = 0;
 * tape_t *t = tape_open(tape_device_file, "rw", &cfg);
 * if (!t) {
 *     // File error: check errno
 * }
 * @endcode
 */
static tape_error_t
/* NOLINTNEXTLINE(readability-non-const-parameter) - stream is modified */
file_open(tape_t *stream, const char *mode, const tape_config *config) {
    file_private *priv;
    tape_file_config *cfg;
    char fmode[4] = {0};

    (void)mode;  /* Unused: tape.c parses it into stream->mode */

    cfg = GET_DRIVER_CONFIG(config, file);

    if (cfg == NULL
        || cfg->filename == NULL
        || cfg->tape_delay_ms > TAPE_DELAY_MAX_MS)
        return TAPE_ERR_INVALID_PARAM;

    priv = malloc(sizeof(file_private));
    if (priv == NULL) return TAPE_ERR_SYSTEM;
    priv->fp = NULL;
    priv->config.tape_delay_ms = cfg->tape_delay_ms;
    priv->config.filename = malloc(strlen(cfg->filename) + 1);
    if (priv->config.filename == NULL) {
        free(priv);
        return TAPE_ERR_SYSTEM;
    }
    strcpy(priv->config.filename, cfg->filename);

    /* Derive the fopen() string from the flags the core already
       parsed. The mode string itself is not parsed here: tape.c owns
       that, and stream->mode is read-only input to a driver. */
    if ((stream->mode & TAPE_MODE_READ) &&
        (stream->mode & TAPE_MODE_WRITE)) {
        strcpy(fmode, "r+b");
    } else if (stream->mode & TAPE_MODE_WRITE) {
        strcpy(fmode, "wb");
    } else {
        strcpy(fmode, "rb");
    }

    /* Try to open BEFORE assigning to stream->private */
    priv->fp = fopen(priv->config.filename, fmode);
    if (priv->fp == NULL) {
        free(priv->config.filename);
        free(priv);
        priv = NULL;
        return TAPE_ERR_NOT_FOUND;
    }

    /* Only assign if everything succeeded */
    stream->private = priv;
    return TAPE_SUCCESS;
}

/**
 * @brief Reads data from the tape file
 *
 * Reads up to nmemb*size bytes from the current file position into
 * the provided buffer, emulating IBM PC 5150 cassette reading. Reads
 * in blocks of TAPE_DATA_BLOCK_SIZE (256 bytes), copying only the
 * valid bytes to the buffer and ignoring padding (repeated bytes at
 * the end of each block). If the file ends before reading the
 * requested size, sets specific errors based on the position.
 *
 * @param[in]  stream Pointer to opened tape stream
 * @param[out] ptr    Destination buffer (caller-allocated)
 * @param[in]  size   Size of each element in bytes
 * @param[in]  nmemb  Number of elements to read
 *
 * @return Number of complete elements successfully read. May be less
 *         than nmemb if:
 *         - EOF reached before reading the requested size (partial
 *           read)
 *         - Invalid file format (block size mismatch)
 *         - I/O error occurred
 *
 * @par Error Handling
 * On error, stream->error is set to:
 * - TAPE_ERR_TIMEOUT: EOF reached at the start (0 bytes read in
 *   first block)
 * - TAPE_ERR_INVALID_DATA: I/O error (ferror), EOF after partial
 *   read, or block read less than TAPE_DATA_BLOCK_SIZE (invalid
 *   file format)
 *
 * @note Partial reads are valid: check return value vs nmemb
 * @note Use tape_error() to distinguish EOF vs I/O error vs invalid
 *       format
 * @note Applies tape_delay_ms if configured before starting read
 */

static size_t
file_read(tape_t *stream, void *ptr, size_t size, size_t nmemb) {
    file_private *priv = GET_PRIVATE_CONFIG(stream, file_private);
    size_t total_bytes = size * nmemb;
    size_t bytes_read = 0;
    size_t valid_bytes = 0;
    unsigned char block[TAPE_DATA_BLOCK_SIZE];

    if (priv->config.tape_delay_ms > 0) delay(priv->config.tape_delay_ms);

    while (bytes_read < total_bytes) {
        size_t to_read = TAPE_DATA_BLOCK_SIZE;
        size_t read = fread(block, 1, to_read, priv->fp);

        if (ferror(priv->fp)) {
            stream->error = TAPE_ERR_INVALID_DATA;
            break;
        }

        if (read == 0) {
            /* NOLINTNEXTLINE(bugprone-branch-clone) */
            if (bytes_read == 0) {
                stream->error = TAPE_ERR_TIMEOUT;
            } else {
                stream->error = TAPE_ERR_INVALID_DATA;
            }
            break;
        }

        if (read < to_read) {
            stream->error = TAPE_ERR_INVALID_DATA;
            break;
        }

        valid_bytes = (total_bytes - bytes_read < read)
                                ? total_bytes - bytes_read
                                : read;
        memcpy((unsigned char *)ptr + bytes_read, block, valid_bytes);
        bytes_read += valid_bytes;
    }

    if (bytes_read == total_bytes) {
        stream->error = TAPE_SUCCESS;
    }

    return bytes_read / size;
}




/*
 * file_write - Writes data to the tape file
 *
 * Writes nmemb*size bytes from the provided buffer to the current
 * file position. Simulates motor behavior if configured.
 *
 * Parameters
 * ----------
 * stream : tape_t *
 *          Pointer to opened tape stream
 * ptr    : const void *
 *          Source buffer containing data to write
 * size   : size_t
 *          Size of each element in bytes
 * nmemb  : size_t
 *          Number of elements to write
 *
 * Returns
 * -------
 * size_t
 *          Number of complete elements successfully written. May be less
 *          than nmemb if:
 *          - Disk full (sets TAPE_ERR_INVALID_DATA)
 *          - Write error occurred (sets TAPE_ERR_INVALID_DATA)
 *
 * Error Handling
 * --------------
 * On error, stream->error is set to:
 * - TAPE_ERR_INVALID_DATA: fwrite() returned < nmemb (I/O error)
 *
 * Notes
 * -----
 * - Partial writes indicate disk full or I/O error
 * - Use fflush() externally if immediate disk commit is required
 * - Padding bytes are format overhead, not user payload. They are
 *   never counted in the return value, but they CAN fail the
 *   operation: a block that is not TAPE_DATA_BLOCK_SIZE bytes long
 *   is not a valid tape block.
 * - Consequently the caller can legally observe a return value equal
 *   to nmemb together with a non-TAPE_SUCCESS tape_error(), when
 *   every payload byte reached the file but the trailing padding did
 *   not. Always check tape_error(); the return value alone does not
 *   prove success. This mirrors the read contract documented in
 *   tape.h.
 */
static size_t
file_write(tape_t *stream, const void *ptr, size_t size, size_t nmemb) {
    file_private *priv = GET_PRIVATE_CONFIG(stream, file_private);
    size_t total_bytes = size * nmemb;
    size_t bytes_written = 0;
    size_t written = 0;
    size_t i = 0;
    const unsigned char *data = (const unsigned char *)ptr;
    unsigned char fill_byte;
    tape_error_t status = TAPE_SUCCESS;

    if (priv->config.tape_delay_ms > 0) delay(priv->config.tape_delay_ms);

    while (bytes_written < total_bytes) {
        size_t block_size = TAPE_DATA_BLOCK_SIZE;
        size_t remaining = total_bytes - bytes_written;
        if (remaining < block_size) {
            block_size = remaining;
            fill_byte = data[bytes_written + block_size - 1];
        }

        written = fwrite(data + bytes_written, 1, block_size, priv->fp);
        bytes_written += written;

        if (written < block_size) {
            status = TAPE_ERR_INVALID_DATA;
            break;
        }

        if (remaining < TAPE_DATA_BLOCK_SIZE) {
            size_t fill_count = TAPE_DATA_BLOCK_SIZE - block_size;
            for (i = 0; i < fill_count; ++i) {
                if (fwrite(&fill_byte, 1, 1, priv->fp) != 1) {
                    status = TAPE_ERR_INVALID_DATA;
                    break;
                }
            }
            if (status != TAPE_SUCCESS) break;
        }
    }

    stream->error = status;
    return bytes_written / size;
}

/**
 * @brief Closes the tape file and releases resources
 *
 * Closes the file handle, frees allocated memory and resets
 * stream->private to NULL.
 *
 * @param[in] stream Pointer to opened tape stream
 *
 * @return TAPE_SUCCESS if closed successfully,
 *         TAPE_ERR_SYSTEM if fclose() fails (rare: buffering issues)
 *
 * @note Memory is ALWAYS freed, even if fclose() fails
 * @note Safe to call even if stream->private is NULL (no-op)
 * @note Error return is informational only (memory is still freed)
 * @note Caller must NOT use stream pointer after this call
 *
 * @par Example
 * @code{.c}
 * if (file_close(stream) != TAPE_SUCCESS) {
 *     // Log warning: file may not be properly flushed
 *     // Stream is STILL invalid - do not reuse
 * }
 * @endcode
 */
static tape_error_t file_close(tape_t *stream) {
    file_private *priv = GET_PRIVATE_CONFIG(stream, file_private);
    tape_error_t ret = TAPE_SUCCESS;

    if (fclose(priv->fp) != 0) {
        ret = TAPE_ERR_SYSTEM;
    }
    free(priv->config.filename);
    free(priv);
    stream->private = NULL;

    return ret;
}


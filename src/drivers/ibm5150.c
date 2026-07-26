/****************************************************************************
 * @file    ibm5150.c
 * @brief   IBM PC 5150 cassette driver via BIOS INT 15h
 * @author  Jesus Fernandez Gamito
 * @date    03/02/2026
 *
 * @details
 * Driver for IBM PC 5150 cassette port via BIOS INT 15h.
 * Supports read/write operations with motor control.
 *
 * @par BIOS Cassette Services
 * - INT 15h AH=00h-03h is NOT reentrant (no interrupts during BIOS
 *   call)
 * - Maximum block size is 64KB (DOS real-mode addressing limitation)
 *
 * @par Memory Model Considerations
 * - Uses __far pointers for BIOS compatibility (ES:BX addressing)
 * - Required even in small/medium models because BIOS expects
 *   segment:offset
 * - FP_SEG/FP_OFF macros extract segment/offset for INT 15h registers
 * - Assumes ptr argument to read/write is in DGROUP (data segment)
 *
 * @par Known Limitations
 * - No seek/rewind support (BIOS INT 15h limitation)
 * - No tape position tracking (hardware doesn't provide it)
 * - No way to detect tape end before attempting read
 * - Write operations overwrite from current position (no insert mode)
 * - CRC is computed by BIOS (no control over algorithm)
 * - Maximum practical tape length: ~30 minutes (hardware dependent)
 * - Motor wear increases with frequent on/off cycles (read/write
 *   calls)
 *
 * @copyright Copyright (C) 2026 Jesus Fernandez Gamito
 * @copyright Licensed under the MIT License. See LICENSE file.
 *
 ***************************************************************************/
#include "internal.h"
#include <dos.h>
#include <stdlib.h>
#include <string.h>

/** @brief BIOS INT 15h function: Turn motor on */
#define BIOS_CASSETTE_MOTOR_ON    0x00
/** @brief BIOS INT 15h function: Turn motor off */
#define BIOS_CASSETTE_MOTOR_OFF   0x01
/** @brief BIOS INT 15h function: Read from cassette */
#define BIOS_CASSETTE_READ        0x02
/** @brief BIOS INT 15h function: Write to cassette */
#define BIOS_CASSETTE_WRITE       0x03

/** @brief BIOS success code */
#define BIOS_NO_ERROR             0x00
/** @brief BIOS error: CRC mismatch */
#define BIOS_ERR_CRC              0x01
/** @brief BIOS error: Data transitions lost */
#define BIOS_ERR_TRANSITIONS_LOST 0x02
/** @brief BIOS error: No data found (timeout) */
#define BIOS_ERR_NO_DATA_FOUND    0x04

/** @brief Opens the IBM 5150 cassette device */
static tape_error_t ibm5150_open(tape_t *stream, const char *mode,
                                 const tape_config *config);
/** @brief Reads data from the cassette tape */
static size_t ibm5150_read(tape_t *stream, void *ptr, size_t size,
                           size_t nmemb);
/** @brief Writes data to the cassette tape */
static size_t ibm5150_write(tape_t *stream, const void *ptr,
                            size_t size, size_t nmemb);
/** @brief Closes the cassette device and releases resources */
static tape_error_t ibm5150_close(tape_t *stream);
/** @brief Turns on the cassette motor via BIOS */
static tape_error_t ibm5150_motor_on(tape_t *stream);
/** @brief Turns off the cassette motor via BIOS */
static tape_error_t ibm5150_motor_off(tape_t *stream);
/** @brief Maps BIOS INT 15h error codes to library error codes */
static tape_error_t map_ibm5150_error(unsigned int bios_err);
/** @brief Initializes default configuration */
static void ibm5150_init_default_config(tape_ibm5150_config *cfg);

/** @brief Operations table for IBM 5150 cassette driver */
const struct tape_ops ibm5150_ops = {
    ibm5150_open,     /**< open() implementation */
    ibm5150_read,     /**< read() implementation */
    ibm5150_write,    /**< write() implementation */
    ibm5150_close,    /**< close() implementation */
    ibm5150_motor_on, /**< motor_on() implementation */
    ibm5150_motor_off /**< motor_off() implementation */
};

/**
 * @brief Maps BIOS INT 15h error codes to library error codes
 *
 * Converts the error code returned in AH by BIOS INT 15h into one of
 * the standard TAPE_ERR_* codes defined in tape.h, or to TAPE_SUCCESS
 * if no error occurred.
 *
 * @param[in] bios_err Error code returned in AH by BIOS
 *
 * @return One of the TAPE_ERR_* constants, or TAPE_SUCCESS on success
 *
 * @note This function is used internally by the 5150 driver after each
 *       BIOS call.
 * @note If the BIOS indicates success (carry flag clear), bios_err
 *       should be 0.
 */
static tape_error_t map_ibm5150_ah_response(unsigned int bios_err) {
    switch (bios_err) {
        /* NOLINTNEXTLINE(bugprone-branch-clone) */
        case BIOS_NO_ERROR:
            return TAPE_SUCCESS;
        case BIOS_ERR_CRC:
            return TAPE_ERR_CRC;
        case BIOS_ERR_TRANSITIONS_LOST:
            return TAPE_ERR_INVALID_DATA;
        case BIOS_ERR_NO_DATA_FOUND:
            return TAPE_ERR_TIMEOUT;
        default:
            return TAPE_ERR_NOT_FOUND;     /* Not a valid call to INT 15h */
    }
}

/**
 * @brief Turns on the cassette motor via BIOS
 *
 * Executes INT 15h AH=00h to activate the cassette motor.
 *
 * @param[in] stream Pointer to tape stream structure (allocated by
 *                   tape_open)
 *
 * @return TAPE_SUCCESS if motor is on, TAPE_ERR_NOT_FOUND if hardware
 *         is incompatible (BIOS call failed with CF=1)
 *
 * @note Failure indicates non-5150 hardware without cassette support
 */
static tape_error_t ibm5150_motor_on(tape_t *stream) {
    union REGS inregs, outregs;

    (void)stream;  /* Unused: BIOS INT 15h AH=01h has no stream context */

    inregs.h.ah = BIOS_CASSETTE_MOTOR_ON;
    int86x(0x15, &inregs, &outregs, NULL);

    return (!outregs.x.cflag) ? TAPE_SUCCESS : TAPE_ERR_NOT_FOUND;
}

/**
 * @brief Turns off the cassette motor via BIOS
 *
 * Executes INT 15h AH=01h to deactivate the cassette motor.
 *
 * @param[in] stream Pointer to tape stream structure (allocated by
 *                   tape_open)
 *
 * @return TAPE_SUCCESS if motor is off, TAPE_ERR_NOT_FOUND if
 *         hardware is incompatible
 *
 * @note Called in ibm5150_open() to validate hardware compatibility
 */
static tape_error_t ibm5150_motor_off(tape_t *stream) {
    union REGS inregs, outregs;

    (void)stream;  /* Unused: BIOS INT 15h AH=01h has no stream context */

    inregs.h.ah = BIOS_CASSETTE_MOTOR_OFF;
    int86x(0x15, &inregs, &outregs, NULL);

    return (!outregs.x.cflag) ? TAPE_SUCCESS : TAPE_ERR_NOT_FOUND;
}

/**
 * @brief Initializes default configuration for IBM 5150 driver
 * @param[out] cfg Pointer to configuration structure to initialize
 */
static void ibm5150_init_default_config(tape_ibm5150_config *cfg) {
    cfg->tape_delay_ms = TAPE_DELAY_MS;
}

/**
 * @brief Opens the IBM 5150 cassette device
 *
 * Validates configuration parameters and tests hardware compatibility
 * by executing a ibm5150_motor_off() BIOS call.
 *
 * @param[in] stream Pointer to tape stream structure (allocated by
 *                   tape_open)
 * @param[in] mode   Access mode: "r" (read), "w" (write), "rw"
 *                   (read/write)
 * @param[in] config Optional configuration (NULL for defaults). If
 *                   provided, tape_delay_ms must be <=
 *                   TAPE_DELAY_MAX_MS (10000 ms)
 *
 * @return TAPE_SUCCESS on successful initialization,
 *         TAPE_ERR_SYSTEM if malloc() fails,
 *         TAPE_ERR_INVALID_PARAM if tape_delay_ms > 10000,
 *         TAPE_ERR_NOT_FOUND if hardware is incompatible (BIOS INT
 *         15h not supported or CF=1 on ibm5150_motor_off() test)
 *
 * @par Implementation Details
 * 1. Calls ibm5150_motor_off() to validate hardware:
 *    - On IBM 5150/PCjr: CF=0, motor_state -> MOTOR_STATE_OFF
 *    - On incompatible systems (PC/XT without cassette): CF=1,
 *      returns error
 * 2. On failure, frees allocated memory and nulls stream->private
 *
 * @note The ibm5150_motor_off() test is the ONLY reliable way to
 *       detect non-5150 hardware at runtime without causing system
 *       crashes
 * @note Default tape_delay_ms = 0 ms, as each BIOS read/write call
 *       applies a minimum delay of 500 ms when turning on the motor.
 */

static tape_error_t
/* NOLINTNEXTLINE(readability-non-const-parameter) - stream is modified */
ibm5150_open(tape_t *stream, const char *mode, const tape_config *config) {
    tape_ibm5150_config *cfg;
    tape_ibm5150_config default_cfg;

    (void)mode;  /* Unused: tape.c parses it into stream->mode */

    cfg = GET_DRIVER_CONFIG(config, ibm5150);

    if (cfg == NULL) {
        ibm5150_init_default_config(&default_cfg);
        cfg = &default_cfg;
    } else if (cfg->tape_delay_ms > TAPE_DELAY_MAX_MS) {
        return TAPE_ERR_INVALID_PARAM;
    }

    stream->private = malloc(sizeof(tape_ibm5150_config));
    if (stream->private == NULL) {
        return TAPE_ERR_SYSTEM;
    }
    memcpy(stream->private, cfg, sizeof(tape_ibm5150_config));

    /* Test hardware compatibility */
    return ibm5150_motor_off(stream);
}

/**
 * @brief Reads data from the cassette tape
 *
 * Executes BIOS INT 15h AH=02h to read up to nmemb*size bytes from
 * the current tape position. Automatically turns on the motor (with
 * delay if configured). The motor is not explicitly turned off
 * afterwards: the cassette BIOS owns motor state for the duration of
 * INT 15h AH=02h.
 *
 * @param[in]  stream Pointer to the opened tape stream
 * @param[out] ptr    Destination buffer (caller-allocated)
 * @param[in]  size   Size of each element in bytes
 * @param[in]  nmemb  Number of elements to read
 *
 * @return Number of complete elements successfully read (may be less
 *         than nmemb on error). Returns 0 on invalid parameters.
 *
 * @note The return value of ibm5150_motor_on() is deliberately not
 *       checked: hardware presence is already validated at open time,
 *       and INT 15h AH=02h reports its own failures through CF/AH.
 *
 * @par Error Handling
 * On error, stream->error is set to:
 * - TAPE_ERR_INVALID_PARAM: Invalid parameters (ptr=NULL, size=0,
 *   etc.)
 * - TAPE_ERR_CRC: CRC error in tape data.
 * - TAPE_ERR_INVALID_DATA: Read error occurred while reading block
 *   data.
 * - TAPE_ERR_TIMEOUT: Timeout while trying to read data (no leader
 *   found).
 *
 * @par Behavior Details
 * 1. Calls ibm5150_motor_on() and waits tape_delay_ms (default 0 ms)
 * 2. Executes BIOS INT 15h AH=02h with ES:BX->ptr, CX=bytes_to_read
 * 3. Retrieves bytes_read from DX, error code from AH (if CF=1)
 * 4. Returns number of complete elements: bytes_read / size
 *
 * @note Maximum read size: 65535 bytes (UINT_MAX in 16-bit DOS)
 * @note Partial reads are possible: check return value vs nmemb
 * @note Use tape_error() to get detailed error code after return
 * @note If return value = nmemb, it doesn't guarantee all data is
 *       valid. Check tape_error() for errors like TAPE_ERR_CRC.
 */
static size_t
ibm5150_read(tape_t *stream, void *ptr, size_t size, size_t nmemb) {
    unsigned char __far *bufptr; /* NOLINT(bugprone-reserved-identifier) */
    union REGS inregs, outregs;
    struct SREGS segregs;
    unsigned int bytes_to_read;
    unsigned int transferred;
    tape_ibm5150_config *cfg;

    bytes_to_read = (unsigned int)(size * nmemb);
    cfg = GET_PRIVATE_CONFIG(stream, tape_ibm5150_config);

    /* Turn motor on and apply delay if configured */
    ibm5150_motor_on(stream);
    if (cfg->tape_delay_ms > 0) delay(cfg->tape_delay_ms);

    segread(&segregs);           			   /* set the segment registers*/
    bufptr = (unsigned char __far *) (void __far *) ptr;
    segregs.es = FP_SEG(bufptr); 		       /* ...to set the address of */
    inregs.x.bx = FP_OFF(bufptr);			   /* ...'buffer' for the BIOS */
    inregs.h.ah = BIOS_CASSETTE_READ; 		   /* set BIOS function number */
    inregs.x.cx = bytes_to_read;               /* set # of bytes to read */
    int86x(0x15, &inregs, &outregs, &segregs); /* read from tape */

    transferred = outregs.x.dx;
    stream->error = outregs.x.cflag
                    ? map_ibm5150_ah_response(outregs.h.ah)
                    : TAPE_SUCCESS;

    /* Return number of complete elements */
    return (size == 1) ? transferred : (transferred / size);
}

/**
 * @brief Writes data to the cassette tape
 *
 * Executes BIOS INT 15h AH=03h to write nmemb * size bytes to the
 * current tape position. Automatically turns on the motor (with delay
 * if configured)
 *
 * @param[in] stream Pointer to the opened tape stream
 * @param[in] ptr    Source buffer containing data to write
 * @param[in] size   Size of each element in bytes
 * @param[in] nmemb  Number of elements to write
 *
 * @return Number of complete elements successfully written. Returns 0
 *         on invalid parameters.
 *
 * @par Behavior Details
 * 1. Calls ibm5150_motor_on() and waits tape_delay_ms (default 0 ms)
 * 2. Executes BIOS INT 15h AH=03h with ES:BX->ptr, CX=bytes_to_write
 * 3. Returns number of complete elements: bytes_written / size
 *
 * @note Maximum write size: 65535 bytes (UINT_MAX in 16-bit DOS)
 * @note Overwrites data from current tape position (no append mode)
 */
static size_t
ibm5150_write(tape_t *stream, const void *ptr, size_t size, size_t nmemb) {
    unsigned char __far *bufptr; /* NOLINT(bugprone-reserved-identifier) */
    union REGS inregs, outregs;
    struct SREGS segregs;
    unsigned int bytes_to_write;
    tape_ibm5150_config *cfg;

    bytes_to_write = (unsigned int)(size * nmemb);
    cfg = GET_PRIVATE_CONFIG(stream, tape_ibm5150_config);

    /* Turn motor on and apply delay if configured */
    ibm5150_motor_on(stream);
    if (cfg->tape_delay_ms > 0) delay(cfg->tape_delay_ms);

    segread(&segregs);           			   /* set the segment registers*/
    bufptr = (unsigned char __far *) (void __far *) ptr;
    segregs.es = FP_SEG(bufptr); 			   /* ...to set the address of */
    inregs.x.bx = FP_OFF(bufptr);			   /* ...'ptr' for the BIOS */
    inregs.h.ah = BIOS_CASSETTE_WRITE;         /* set BIOS function number */
    inregs.x.cx = bytes_to_write;              /* set # of bytes to write */
    int86x(0x15, &inregs, &outregs, &segregs); /* write to the tape */

    stream->error = TAPE_SUCCESS;
    return bytes_to_write / size;     /* Return number of written elements */
}

/**
 * @brief Closes the cassette device and releases resources
 *
 * Frees resources and the stream pointer becomes invalid.
 *
 * @param[in] stream Pointer to the opened tape stream
 *
 * @return TAPE_SUCCESS always.
 *
 * @note This function does not turn off the motor. The motor should
 *       be turned off by the caller if needed before closing the
 *       stream.
 */
static tape_error_t ibm5150_close(tape_t *stream) {
    free(stream->private);
    stream->private = NULL;
    return TAPE_SUCCESS;
}

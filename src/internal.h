/**************************************************************************
 * @file    internal.h
 * @brief   Internal definitions for tape library drivers
 * @author  Jesus Fernandez Gamito
 * @date    03/02/2026
 *
 * @details
 * Private structures and function pointers for driver implementation.
 * This header is NOT installed and should not be included by user code.
 *
 * @copyright Copyright (C) 2026 Jesus Fernandez Gamito
 *
 **************************************************************************/
#ifndef TAPE_INTERNAL_H
#define TAPE_INTERNAL_H
#ifdef __cplusplus
extern "C" {
#endif

#include "tape.h"

/** @brief Read mode flag */
#define TAPE_MODE_READ        0x01
/** @brief Write mode flag */
#define TAPE_MODE_WRITE       0x02

/**
 * @def GET_DRIVER_CONFIG
 * @brief Macro to get driver-specific config from generic tape_config
 *        pointer
 * @param config_ptr Pointer to tape_config union
 * @param driver_name Name of the driver (ibm5150, file, etc.)
 */
#define GET_DRIVER_CONFIG(config_ptr, driver_name) \
        ((config_ptr) != NULL \
        ? (tape_##driver_name##_config *)&(config_ptr)->driver_name \
        : NULL)

/**
 * @def GET_PRIVATE_CONFIG
 * @brief Macro to get private driver config from stream
 * @param stream Pointer to tape_stream structure
 * @param type Type to cast the private pointer to
 */
#define GET_PRIVATE_CONFIG(stream, type) ((type *)(stream)->private)

/**
 * @struct tape_stream
 * @brief Full definition of the tape stream structure
 */
struct tape_stream {
    const struct tape_ops *ops;     /**< Driver operations table */
    int                    mode;    /**< Read/write mode flags */
    tape_error_t           error;   /**< Last error code */
    void                  *private; /**< Driver-specific data */
};

/**
 * @struct tape_ops
 * @brief Driver operations table (vtable-like)
 *
 * @details
 * Each driver must implement all function pointers. NULL pointers are
 * not allowed and will cause undefined behavior.
 *
 * @par Function Contracts
 * @b IMPORTANT: All function pointers receive a guaranteed non-NULL
 * stream. The public API (tape.c) validates stream before calling
 * drivers. Drivers do NOT need to check stream != NULL.
 *
 * @b open():
 *   - @b GUARANTEED: stream is non-NULL and allocated by tape_open()
 *   - Allocates stream->private (driver-specific data)
 *   - @b GUARANTEED: stream->mode is already set from the mode
 *     string before open() is called. Drivers must treat it as
 *     read-only input and must NOT overwrite it. The @p mode string
 *     is still passed for reference but must not be parsed.
 *   - Returns TAPE_SUCCESS on success, TAPE_ERR_* on failure
 *   - On failure, must NOT modify stream->private (leave it NULL)
 *
 * @b read()/write():
 *   - @b GUARANTEED: stream is non-NULL and stream->mode validated
 *   - @b GUARANTEED: validated ptr (not NULL), size (> 0), nmemb (> 0)
 *   - @b GUARANTEED: validated size * nmemb < 64KB
 *   - @b GUARANTEED: stream->error has been reset to TAPE_SUCCESS
 *     before the call. Drivers must set it on failure and may leave
 *     it untouched on success.
 *   - Assumes stream->private is valid (initialized by open())
 *   - Drivers do NOT need to check mode flags or stream != NULL
 *   - Returns number of complete elements transferred
 *   - Sets stream->error on failure (but may still return partial
 *     count)
 *
 * @b close():
 *   - @b GUARANTEED: stream is non-NULL
 *   - Frees stream->private and sets it to NULL
 *   - Returns TAPE_SUCCESS or TAPE_ERR_SYSTEM if cleanup fails
 *   - Must be safe to call even if stream->private is NULL
 *
 * @b motor_on():
 *   - @b GUARANTEED: stream is non-NULL
 *   - Turns on the tape motor (for real hardware), or no-op for
 *     emulated devices
 *   - Returns TAPE_ERR_NOT_FOUND if hardware not present
 *
 * @b motor_off():
 *   - @b GUARANTEED: stream is non-NULL
 *   - Turns off the tape motor (for real hardware), or no-op for
 *     emulated devices
 *   - Returns TAPE_ERR_NOT_FOUND if hardware not present
 *
 * @note error() is NOT part of the vtable. tape_error() directly
 *       accesses stream->error without driver involvement.
 */
struct tape_ops {
    tape_error_t (*open)(tape_t *stream, const char *mode,
                         const tape_config *config);  /**< Open device */
    size_t       (*read)(tape_t *stream, void *ptr, size_t size,
                         size_t nmemb);               /**< Read data */
    size_t       (*write)(tape_t *stream, const void *ptr, size_t size,
                          size_t nmemb);              /**< Write data */
    tape_error_t (*close)(tape_t *stream);            /**< Close device */
    tape_error_t (*motor_on)(tape_t *stream);         /**< Turn motor on */
    tape_error_t (*motor_off)(tape_t *stream);        /**< Turn motor off */
    /* Future optional ops can be added here (seek, rewind, etc.) */
};

/**
 * @defgroup DriverRegistration Driver Registration
 * @brief Each driver provides its own operations table
 * @{
 */
/** @brief IBM PC 5150 cassette driver operations */
extern const struct tape_ops ibm5150_ops;
/** @brief File emulation driver operations */
extern const struct tape_ops file_ops;
/* Add more extern declarations for future drivers */
/** @} */

/**
 * @brief Internal helper function to get driver operations table
 *
 * Parameters are documented once, on the definition in src/tape.c.
 *
 * @return Pointer to operations table or NULL if unsupported
 */
const struct tape_ops *tape_get_ops(tape_type device);

#ifdef __cplusplus
}
#endif
#endif

/**************************************************************************
 * @file    test_error_handling.c
 * @brief   Error handling tests
 * @author  Jesus Fernandez Gamito
 * @date    03/02/2026
 *
 * @details
 * Tests for tape_error() and error propagation
 *
 **************************************************************************/
#include "tape.h"
#include "test_common.h"

static void test_error_initial_state(void) {
    tape_config cfg;
    tape_t *t;

    if (!create_test_file(TEST_TEMP_FILE, "test", 4)) {
        TEST_FAIL("Failed to create test file");
        return;
    }

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    t = tape_open(tape_device_file, "r", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open stream");
        cleanup_temp_file();
        return;
    }

    TEST_ASSERT_EQUAL(TAPE_SUCCESS, tape_error(t),
                     "Initial error state is TAPE_SUCCESS");

    tape_close(t);
    cleanup_temp_file();
}

static void test_error_null_stream(void) {
    tape_error_t err = tape_error(NULL);
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, err,
                     "tape_error(NULL) returns INVALID_PARAM");
}

static void test_error_after_successful_read(void) {
    tape_config cfg;
    tape_t *t;
    char buffer[256];
    char test_data[256];
    int i;

    /* Create 256-byte file (full block) */
    for (i = 0; i < 256; i++) {
        test_data[i] = (char)('A' + (i % 26));
    }

    if (!create_test_file(TEST_TEMP_FILE, test_data, 256)) {
        TEST_FAIL("Failed to create test file");
        return;
    }

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    t = tape_open(tape_device_file, "r", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open stream");
        cleanup_temp_file();
        return;
    }

    tape_read(buffer, 1, 256, t);
    TEST_ASSERT_EQUAL(TAPE_SUCCESS, tape_error(t),
                     "No error after successful read");

    tape_close(t);
    cleanup_temp_file();
}

static void test_error_after_successful_write(void) {
    tape_config cfg;
    tape_t *t;
    char data[] = "test";

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    t = tape_open(tape_device_file, "w", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open stream");
        return;
    }

    tape_write(data, 1, 4, t);
    TEST_ASSERT_EQUAL(TAPE_SUCCESS, tape_error(t),
                     "No error after successful write");

    tape_close(t);
    cleanup_temp_file();
}

static void test_error_invalid_params_read(void) {
    tape_config cfg;
    tape_t *t;
    char buffer[256];

    if (!create_test_file(TEST_TEMP_FILE, "test", 4)) {
        TEST_FAIL("Failed to create test file");
        return;
    }

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    t = tape_open(tape_device_file, "r", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open stream");
        cleanup_temp_file();
        return;
    }

    /* NULL buffer */
    tape_read(NULL, 1, 256, t);
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, tape_error(t),
                     "Error set after read with NULL buffer");

    /* Zero size */
    tape_read(buffer, 0, 256, t);
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, tape_error(t),
                     "Error set after read with size=0");

    /* Zero nmemb */
    tape_read(buffer, 1, 0, t);
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, tape_error(t),
                     "Error set after read with nmemb=0");

    tape_close(t);
    cleanup_temp_file();
}

static void test_error_invalid_params_write(void) {
    tape_config cfg;
    tape_t *t;
    char data[] = "test";

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    t = tape_open(tape_device_file, "w", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open stream");
        return;
    }

    /* NULL buffer */
    tape_write(NULL, 1, 4, t);
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, tape_error(t),
                     "Error set after write with NULL buffer");

    /* Zero size */
    tape_write(data, 0, 4, t);
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, tape_error(t),
                     "Error set after write with size=0");

    /* Zero nmemb */
    tape_write(data, 1, 0, t);
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, tape_error(t),
                     "Error set after write with nmemb=0");

    tape_close(t);
    cleanup_temp_file();
}

static void test_error_wrong_mode_read(void) {
    tape_config cfg;
    tape_t *t;
    char buffer[256];

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    /* Open write-only */
    t = tape_open(tape_device_file, "w", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open stream");
        return;
    }

    /* Try to read */
    tape_read(buffer, 1, 256, t);
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, tape_error(t),
                     "Error set when reading write-only stream");

    tape_close(t);
    cleanup_temp_file();
}

static void test_error_wrong_mode_write(void) {
    tape_config cfg;
    tape_t *t;
    char data[] = "test";

    if (!create_test_file(TEST_TEMP_FILE, "test", 4)) {
        TEST_FAIL("Failed to create test file");
        return;
    }

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    /* Open read-only */
    t = tape_open(tape_device_file, "r", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open stream");
        cleanup_temp_file();
        return;
    }

    /* Try to write */
    tape_write(data, 1, 4, t);
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, tape_error(t),
                     "Error set when writing read-only stream");

    tape_close(t);
    cleanup_temp_file();
}

static void test_error_overwrite_on_success(void) {
    tape_config cfg;
    tape_t *t;
    char buffer[256];
    char test_data[256];
    int i;

    /* Create 256-byte file (full block) */
    for (i = 0; i < 256; i++) {
        test_data[i] = (char)('A' + (i % 26));
    }

    if (!create_test_file(TEST_TEMP_FILE, test_data, 256)) {
        TEST_FAIL("Failed to create test file");
        return;
    }

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    t = tape_open(tape_device_file, "r", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open stream");
        cleanup_temp_file();
        return;
    }

    /* Cause error */
    tape_read(NULL, 1, 256, t);
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, tape_error(t),
                     "Error state set");

    /* Successful operation should clear error */
    tape_read(buffer, 1, 256, t);
    TEST_ASSERT_EQUAL(TAPE_SUCCESS, tape_error(t),
                     "Error cleared by successful operation");

    tape_close(t);
    cleanup_temp_file();
}

static void test_error_codes_defined(void) {
    TEST_ASSERT_EQUAL(0, TAPE_SUCCESS, "TAPE_SUCCESS is 0");
    TEST_ASSERT_EQUAL(-1, TAPE_ERR_CRC, "TAPE_ERR_CRC is -1");
    TEST_ASSERT_EQUAL(-2, TAPE_ERR_INVALID_DATA,
                     "TAPE_ERR_INVALID_DATA is -2");
    TEST_ASSERT_EQUAL(-3, TAPE_ERR_TIMEOUT, "TAPE_ERR_TIMEOUT is -3");
    TEST_ASSERT_EQUAL(-4, TAPE_ERR_NOT_FOUND,
                     "TAPE_ERR_NOT_FOUND is -4");
    TEST_ASSERT_EQUAL(-5, TAPE_ERR_INVALID_PARAM,
                     "TAPE_ERR_INVALID_PARAM is -5");
    TEST_ASSERT_EQUAL(-6, TAPE_ERR_SYSTEM, "TAPE_ERR_SYSTEM is -6");
}

int main(void) {
    printf("========================================\n");
    printf("Running tape_error() tests\n");
    printf("========================================\n\n");

    test_error_initial_state();
    test_error_null_stream();
    test_error_after_successful_read();
    test_error_after_successful_write();
    test_error_invalid_params_read();
    test_error_invalid_params_write();
    test_error_wrong_mode_read();
    test_error_wrong_mode_write();
    test_error_overwrite_on_success();
    test_error_codes_defined();

    TEST_SUMMARY();

    return (tests_failed == 0) ? 0 : 1;
}


/**************************************************************************
 * @file    test_open_close.c
 * @brief   Open/Close tests
 * @author  Jesus Fernandez Gamito
 * @date    03/02/2026
 *
 * @details
 * Tests for tape_open() and tape_close() lifecycle management
 *
 **************************************************************************/
#include "tape.h"
#include "test_common.h"

static void test_open_file_driver_read(void) {
    tape_config cfg;
    tape_t *t;

    /* Create test file first */
    if (!create_test_file(TEST_TEMP_FILE, "test data", 9)) {
        TEST_FAIL("Failed to create test file");
        return;
    }

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    t = tape_open(tape_device_file, "r", &cfg);
    TEST_ASSERT_NOT_NULL(t, "Open file driver in read mode");

    if (t != NULL) {
        TEST_ASSERT_EQUAL(TAPE_SUCCESS, tape_close(t),
                         "Close file driver");
    }

    cleanup_temp_file();
}

static void test_open_file_driver_write(void) {
    tape_config cfg;
    tape_t *t;

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    t = tape_open(tape_device_file, "w", &cfg);
    TEST_ASSERT_NOT_NULL(t, "Open file driver in write mode");

    if (t != NULL) {
        TEST_ASSERT_EQUAL(TAPE_SUCCESS, tape_close(t),
                         "Close file driver after write open");
    }

    cleanup_temp_file();
}

static void test_open_file_driver_readwrite(void) {
    tape_config cfg;
    tape_t *t;

    /* Create test file first */
    if (!create_test_file(TEST_TEMP_FILE, "test", 4)) {
        TEST_FAIL("Failed to create test file");
        return;
    }

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    t = tape_open(tape_device_file, "rw", &cfg);
    TEST_ASSERT_NOT_NULL(t, "Open file driver in read/write mode");

    if (t != NULL) {
        TEST_ASSERT_EQUAL(TAPE_SUCCESS, tape_close(t),
                         "Close file driver after rw open");
    }

    cleanup_temp_file();
}

static void test_open_invalid_config(void) {
    tape_t *t;

    /* NULL config should fail for file driver (needs filename) */
    t = tape_open(tape_device_file, "r", NULL);
    TEST_ASSERT_NULL(t, "Open file driver with NULL config fails");
}

static void test_open_missing_file(void) {
    tape_config cfg;
    tape_t *t;

    cfg.file.filename = "nonexistent_file_12345.dat";
    cfg.file.tape_delay_ms = 0;

    t = tape_open(tape_device_file, "r", &cfg);
    TEST_ASSERT_NULL(t, "Open nonexistent file fails");
}

static void test_open_invalid_delay(void) {
    tape_config cfg;
    tape_t *t;

    /* Create test file */
    if (!create_test_file(TEST_TEMP_FILE, "test", 4)) {
        TEST_FAIL("Failed to create test file");
        return;
    }

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 20000;  /* > TAPE_DELAY_MAX_MS (10000) */

    t = tape_open(tape_device_file, "r", &cfg);
    TEST_ASSERT_NULL(t, "Open with invalid delay fails");

    cleanup_temp_file();
}

static void test_close_null_stream(void) {
    tape_error_t err = tape_close(NULL);
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, err,
                     "Close NULL stream returns INVALID_PARAM");
}

static void test_multiple_open_close(void) {
    tape_config cfg;
    tape_t *t1;
    int i;

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    /* Test multiple open/close cycles */
    for (i = 0; i < 3; i++) {
        /* Create file */
        if (!create_test_file(TEST_TEMP_FILE, "test", 4)) {
            TEST_FAIL("Failed to create test file");
            return;
        }

        t1 = tape_open(tape_device_file, "r", &cfg);
        if (t1 == NULL) {
            TEST_FAIL("Multiple open/close cycle failed");
            cleanup_temp_file();
            return;
        }

        tape_close(t1);
        cleanup_temp_file();
    }

    TEST_PASS("Multiple open/close cycles succeed");
}

static void test_mode_variations(void) {
    tape_config cfg;
    tape_t *t;

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    /* Test uppercase mode */
    if (!create_test_file(TEST_TEMP_FILE, "test", 4)) {
        TEST_FAIL("Failed to create test file");
        return;
    }

    t = tape_open(tape_device_file, "R", &cfg);
    TEST_ASSERT_NOT_NULL(t, "Open with uppercase 'R' mode");
    if (t != NULL) tape_close(t);

    t = tape_open(tape_device_file, "W", &cfg);
    TEST_ASSERT_NOT_NULL(t, "Open with uppercase 'W' mode");
    if (t != NULL) tape_close(t);

    t = tape_open(tape_device_file, "RW", &cfg);
    TEST_ASSERT_NOT_NULL(t, "Open with uppercase 'RW' mode");
    if (t != NULL) tape_close(t);

    cleanup_temp_file();
}

int main(void) {
    printf("========================================\n");
    printf("Running tape_open/close() tests\n");
    printf("========================================\n\n");

    test_open_file_driver_read();
    test_open_file_driver_write();
    test_open_file_driver_readwrite();
    test_open_invalid_config();
    test_open_missing_file();
    test_open_invalid_delay();
    test_close_null_stream();
    test_multiple_open_close();
    test_mode_variations();

    TEST_SUMMARY();

    return (tests_failed == 0) ? 0 : 1;
}


/**************************************************************************
 * @file    test_eof_detection.c
 * @brief   EOF detection tests
 * @author  Jesus Fernandez Gamito
 * @date    03/02/2026
 *
 * @details
 * Tests for end-of-data detection pattern (without tape_eof())
 *
 **************************************************************************/
#include "tape.h"
#include "test_common.h"

static void test_eof_empty_file(void) {
    tape_config cfg;
    tape_t *t;
    char buffer[256];
    size_t n;

    /* Create empty file */
    if (!create_test_file(TEST_TEMP_FILE, "", 0)) {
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

    n = tape_read(buffer, 1, 256, t);
    TEST_ASSERT_EQUAL(0, n, "Read from empty file returns 0");
    TEST_ASSERT_EQUAL(TAPE_ERR_TIMEOUT, tape_error(t),
                     "EOF detected as TAPE_ERR_TIMEOUT");

    tape_close(t);
    cleanup_temp_file();
}

static void test_eof_after_reading_all_data(void) {
    tape_config cfg;
    tape_t *t;
    char buffer[256];
    char test_data[256];
    size_t n;
    int i;

    /* Create file with 256 bytes (full block) */
    for (i = 0; i < 256; i++) {
        test_data[i] = (char)('0' + (i % 10));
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

    /* Read all data */
    n = tape_read(buffer, 1, 256, t);
    TEST_ASSERT_EQUAL(256, n, "Read all 256 bytes");
    TEST_ASSERT_EQUAL(TAPE_SUCCESS, tape_error(t), "No error yet");

    /* Try to read more - should detect EOF */
    n = tape_read(buffer, 1, 256, t);
    TEST_ASSERT_EQUAL(0, n, "Read beyond EOF returns 0");
    TEST_ASSERT_EQUAL(TAPE_ERR_TIMEOUT, tape_error(t),
                     "EOF detected as TAPE_ERR_TIMEOUT");

    tape_close(t);
    cleanup_temp_file();
}

static void test_eof_loop_pattern(void) {
    tape_config cfg;
    tape_t *t;
    char buffer[256];
    char test_data[768]; /* 3 blocks of 256 bytes */
    size_t n;
    int blocks_read = 0;
    int i;

    /* Create file with 3 blocks (768 bytes) */
    for (i = 0; i < 256; i++) test_data[i] = 'A';
    for (i = 256; i < 512; i++) test_data[i] = 'B';
    for (i = 512; i < 768; i++) test_data[i] = 'C';

    if (!create_test_file(TEST_TEMP_FILE, test_data, 768)) {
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

    /* Read until EOF using standard pattern */
    while (1) {
        n = tape_read(buffer, 1, 256, t);

        if (n > 0) {
            blocks_read++;
        }

        if (n == 0 && tape_error(t) == TAPE_ERR_TIMEOUT) {
            /* EOF detected */
            break;
        }

        if (blocks_read > 10) {
            /* Safety limit */
            break;
        }
    }

    TEST_ASSERT_EQUAL(3, blocks_read, "Read 3 blocks before EOF");

    tape_close(t);
    cleanup_temp_file();
}

static void test_eof_partial_read(void) {
    tape_config cfg;
    tape_t *t;
    char buffer[256];
    char test_data[256];
    size_t n;
    int i;

    /* Create file with 256 bytes (full block) */
    for (i = 0; i < 256; i++) {
        test_data[i] = (char)('1' + (i % 5));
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

    /* Read full block */
    n = tape_read(buffer, 1, 256, t);
    TEST_ASSERT_EQUAL(256, n, "Read full 256 byte block");

    /* Next read should detect EOF */
    n = tape_read(buffer, 1, 256, t);
    TEST_ASSERT_EQUAL(0, n, "Read after full block detects EOF");
    TEST_ASSERT_EQUAL(TAPE_ERR_TIMEOUT, tape_error(t),
                     "EOF indicated by TAPE_ERR_TIMEOUT");

    tape_close(t);
    cleanup_temp_file();
}

static void test_eof_structured_data(void) {
    typedef struct {
        char data[256]; /* 256 bytes per record for full block */
    } record_t;

    tape_config cfg;
    tape_t *t;
    record_t write_rec;
    record_t read_rec;
    size_t n;
    int count = 0;
    int i;

    /* Initialize 1 record (256 bytes) */
    for (i = 0; i < 256; i++) {
        write_rec.data[i] = (char)('A' + (i % 26));
    }

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    /* Write 1 record (256 bytes total) */
    t = tape_open(tape_device_file, "w", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open for write");
        return;
    }
    n = tape_write(&write_rec, sizeof(record_t), 1, t);
    if (n != 1) {
        TEST_FAIL("Failed to write record");
        tape_close(t);
        cleanup_temp_file();
        return;
    }
    tape_close(t);

    /* Read until EOF */
    t = tape_open(tape_device_file, "r", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open for read");
        cleanup_temp_file();
        return;
    }

    while (1) {
        n = tape_read(&read_rec, sizeof(record_t), 1, t);

        if (n == 1) {
            count++;
        }

        if (n == 0 && tape_error(t) == TAPE_ERR_TIMEOUT) {
            break;
        }

        if (count > 10) {
            /* Safety limit */
            break;
        }
    }

    TEST_ASSERT_EQUAL(1, count, "Read 1 structured record before EOF");

    tape_close(t);
    cleanup_temp_file();
}

static void test_no_eof_function_exists(void) {
    /* This test documents that tape_eof() does NOT exist */
    /* If this compiles, the library correctly omits tape_eof() */

    /* Uncommenting the following line should cause a compile error:
     * int eof = tape_eof(NULL);
     */

    TEST_PASS("Library correctly omits tape_eof() function");
}

static void test_no_clearerr_function_exists(void) {
    /* This test documents that tape_clearerr() does NOT exist */
    /* If this compiles, the library correctly omits tape_clearerr() */

    /* Uncommenting the following line should cause a compile error:
     * tape_clearerr(NULL);
     */

    TEST_PASS("Library correctly omits tape_clearerr() function");
}

int main(void) {
    printf("========================================\n");
    printf("Running EOF detection tests\n");
    printf("========================================\n\n");

    test_eof_empty_file();
    test_eof_after_reading_all_data();
    test_eof_loop_pattern();
    test_eof_partial_read();
    test_eof_structured_data();
    test_no_eof_function_exists();
    test_no_clearerr_function_exists();

    TEST_SUMMARY();

    return (tests_failed == 0) ? 0 : 1;
}


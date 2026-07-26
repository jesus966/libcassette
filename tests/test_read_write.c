/**************************************************************************
 * @file    test_read_write.c
 * @brief   Read/Write tests
 * @author  Jesus Fernandez Gamito
 * @date    03/02/2026
 *
 * @details
 * Tests for tape_read() and tape_write() I/O operations
 *
 **************************************************************************/
#include "tape.h"
#include "test_common.h"

static void test_write_read_simple(void) {
    tape_config cfg;
    tape_t *t;
    char write_data[] = "Hello, tape!";
    char read_data[256];
    size_t n;

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    /* Write data */
    t = tape_open(tape_device_file, "w", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open for write");
        return;
    }

    n = tape_write(write_data, 1, sizeof(write_data), t);
    TEST_ASSERT_EQUAL(sizeof(write_data), n, "Write simple data");
    TEST_ASSERT_EQUAL(TAPE_SUCCESS, tape_error(t),
                     "No error after write");

    tape_close(t);

    /* Read data back */
    memset(read_data, 0, sizeof(read_data));
    t = tape_open(tape_device_file, "r", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open for read");
        cleanup_temp_file();
        return;
    }

    n = tape_read(read_data, 1, sizeof(write_data), t);
    TEST_ASSERT_EQUAL(sizeof(write_data), n, "Read simple data");
    TEST_ASSERT_EQUAL(TAPE_SUCCESS, tape_error(t),
                     "No error after read");
    TEST_ASSERT(memcmp(write_data, read_data, sizeof(write_data)) == 0,
               "Read data matches written data");

    tape_close(t);
    cleanup_temp_file();
}

static void test_write_multiple_blocks(void) {
    tape_config cfg;
    tape_t *t;
    char block1[256];
    char block2[256];
    char block3[128];
    size_t n;
    int i;

    /* Initialize blocks with patterns */
    for (i = 0; i < 256; i++) {
        block1[i] = (char)('A' + (i % 26));
        block2[i] = (char)('0' + (i % 10));
    }
    for (i = 0; i < 128; i++) {
        block3[i] = (char)('Z' - (i % 26));
    }

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    t = tape_open(tape_device_file, "w", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open for write");
        return;
    }

    n = tape_write(block1, 1, 256, t);
    TEST_ASSERT_EQUAL(256, n, "Write block 1");

    n = tape_write(block2, 1, 256, t);
    TEST_ASSERT_EQUAL(256, n, "Write block 2");

    n = tape_write(block3, 1, 128, t);
    TEST_ASSERT_EQUAL(128, n, "Write block 3");

    tape_close(t);
    cleanup_temp_file();
}

static void test_read_null_stream(void) {
    char buffer[256];
    size_t n = tape_read(buffer, 1, 256, NULL);
    TEST_ASSERT_EQUAL(0, n, "Read with NULL stream returns 0");
}

static void test_write_null_stream(void) {
    char buffer[256];
    size_t n = tape_write(buffer, 1, 256, NULL);
    TEST_ASSERT_EQUAL(0, n, "Write with NULL stream returns 0");
}

static void test_read_null_buffer(void) {
    tape_config cfg;
    tape_t *t;
    size_t n;

    if (!create_test_file(TEST_TEMP_FILE, "test", 4)) {
        TEST_FAIL("Failed to create test file");
        return;
    }

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    t = tape_open(tape_device_file, "r", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open for read");
        cleanup_temp_file();
        return;
    }

    n = tape_read(NULL, 1, 256, t);
    TEST_ASSERT_EQUAL(0, n, "Read with NULL buffer returns 0");
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, tape_error(t),
                     "Read with NULL buffer sets INVALID_PARAM");

    tape_close(t);
    cleanup_temp_file();
}

static void test_write_null_buffer(void) {
    tape_config cfg;
    tape_t *t;
    size_t n;

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    t = tape_open(tape_device_file, "w", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open for write");
        return;
    }

    n = tape_write(NULL, 1, 256, t);
    TEST_ASSERT_EQUAL(0, n, "Write with NULL buffer returns 0");
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, tape_error(t),
                     "Write with NULL buffer sets INVALID_PARAM");

    tape_close(t);
    cleanup_temp_file();
}

static void test_read_zero_size(void) {
    tape_config cfg;
    tape_t *t;
    char buffer[256];
    size_t n;

    if (!create_test_file(TEST_TEMP_FILE, "test", 4)) {
        TEST_FAIL("Failed to create test file");
        return;
    }

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    t = tape_open(tape_device_file, "r", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open for read");
        cleanup_temp_file();
        return;
    }

    n = tape_read(buffer, 0, 256, t);
    TEST_ASSERT_EQUAL(0, n, "Read with size=0 returns 0");
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, tape_error(t),
                     "Read with size=0 sets INVALID_PARAM");

    tape_close(t);
    cleanup_temp_file();
}

static void test_read_wrong_mode(void) {
    tape_config cfg;
    tape_t *t;
    char buffer[256];
    size_t n;

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    /* Open in write-only mode */
    t = tape_open(tape_device_file, "w", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open for write");
        return;
    }

    /* Try to read */
    n = tape_read(buffer, 1, 256, t);
    TEST_ASSERT_EQUAL(0, n, "Read on write-only stream returns 0");
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, tape_error(t),
                     "Read on write-only stream sets INVALID_PARAM");

    tape_close(t);
    cleanup_temp_file();
}

static void test_write_wrong_mode(void) {
    tape_config cfg;
    tape_t *t;
    char buffer[256] = "test";
    size_t n;

    if (!create_test_file(TEST_TEMP_FILE, "test", 4)) {
        TEST_FAIL("Failed to create test file");
        return;
    }

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    /* Open in read-only mode */
    t = tape_open(tape_device_file, "r", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open for read");
        cleanup_temp_file();
        return;
    }

    /* Try to write */
    n = tape_write(buffer, 1, 4, t);
    TEST_ASSERT_EQUAL(0, n, "Write on read-only stream returns 0");
    TEST_ASSERT_EQUAL(TAPE_ERR_INVALID_PARAM, tape_error(t),
                     "Write on read-only stream sets INVALID_PARAM");

    tape_close(t);
    cleanup_temp_file();
}

static void test_structured_data(void) {
    typedef struct {
        int id;
        char name[32];
    } record_t;

    tape_config cfg;
    tape_t *t;
    record_t write_rec = {42, "Test Record"};
    record_t read_rec = {0, ""};
    size_t n;

    cfg.file.filename = TEST_TEMP_FILE;
    cfg.file.tape_delay_ms = 0;

    /* Write structured data */
    t = tape_open(tape_device_file, "w", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open for write");
        return;
    }

    n = tape_write(&write_rec, sizeof(record_t), 1, t);
    TEST_ASSERT_EQUAL(1, n, "Write 1 structured element");

    tape_close(t);

    /* Read structured data */
    t = tape_open(tape_device_file, "r", &cfg);
    if (t == NULL) {
        TEST_FAIL("Failed to open for read");
        cleanup_temp_file();
        return;
    }

    n = tape_read(&read_rec, sizeof(record_t), 1, t);
    TEST_ASSERT_EQUAL(1, n, "Read 1 structured element");
    TEST_ASSERT_EQUAL(42, read_rec.id, "Structured data ID matches");
    TEST_ASSERT(strcmp(read_rec.name, "Test Record") == 0,
               "Structured data name matches");

    tape_close(t);
    cleanup_temp_file();
}

int main(void) {
    printf("========================================\n");
    printf("Running tape_read/write() tests\n");
    printf("========================================\n\n");

    test_write_read_simple();
    test_write_multiple_blocks();
    test_read_null_stream();
    test_write_null_stream();
    test_read_null_buffer();
    test_write_null_buffer();
    test_read_zero_size();
    test_read_wrong_mode();
    test_write_wrong_mode();
    test_structured_data();

    TEST_SUMMARY();

    return (tests_failed == 0) ? 0 : 1;
}


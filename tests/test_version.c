/**************************************************************************
 * @file    test_version.c
 * @brief   Version API tests
 * @author  Jesus Fernandez Gamito
 * @date    03/02/2026
 *
 * @details
 * Tests for tape_version() runtime version checking
 *
 **************************************************************************/
#include "tape.h"
#include "test_common.h"

static void test_version_macros(void) {
    TEST_ASSERT(TAPE_VERSION_MAJOR == 1,
                "Version major macro is 1");
    TEST_ASSERT(TAPE_VERSION_MINOR == 0,
                "Version minor macro is 0");
    TEST_ASSERT(TAPE_VERSION_PATCH == 0,
                "Version patch macro is 0");
    TEST_ASSERT(strcmp(TAPE_VERSION_STRING, "1.0.0") == 0,
                "Version string is 1.0.0");
}

static void test_version_function_all_params(void) {
    int major = -1;
    int minor = -1;
    int patch = -1;

    tape_version(&major, &minor, &patch);

    TEST_ASSERT_EQUAL(1, major, "Runtime major version is 1");
    TEST_ASSERT_EQUAL(0, minor, "Runtime minor version is 0");
    TEST_ASSERT_EQUAL(0, patch, "Runtime patch version is 0");
}

static void test_version_function_partial_params(void) {
    int major = -1;
    int minor = -1;
    int patch = -1;

    /* Test querying only major */
    tape_version(&major, NULL, NULL);
    TEST_ASSERT_EQUAL(1, major, "Can query only major version");

    /* Test querying only minor */
    major = -1;
    minor = -1;
    tape_version(NULL, &minor, NULL);
    TEST_ASSERT_EQUAL(-1, major, "Major not modified when NULL");
    TEST_ASSERT_EQUAL(0, minor, "Can query only minor version");

    /* Test querying only patch */
    major = -1;
    patch = -1;
    tape_version(NULL, NULL, &patch);
    TEST_ASSERT_EQUAL(-1, major, "Major not modified when NULL");
    TEST_ASSERT_EQUAL(0, patch, "Can query only patch version");
}

static void test_version_function_null_params(void) {
    /* Should not crash with all NULL pointers */
    tape_version(NULL, NULL, NULL);
    TEST_PASS("tape_version() handles all NULL pointers");
}

static void test_version_compile_runtime_match(void) {
    int major, minor, patch;
    tape_version(&major, &minor, &patch);

    TEST_ASSERT(major == TAPE_VERSION_MAJOR,
                "Runtime major matches compile-time macro");
    TEST_ASSERT(minor == TAPE_VERSION_MINOR,
                "Runtime minor matches compile-time macro");
    TEST_ASSERT(patch == TAPE_VERSION_PATCH,
                "Runtime patch matches compile-time macro");
}

int main(void) {
    printf("========================================\n");
    printf("Running tape_version() tests\n");
    printf("========================================\n\n");

    test_version_macros();
    test_version_function_all_params();
    test_version_function_partial_params();
    test_version_function_null_params();
    test_version_compile_runtime_match();

    TEST_SUMMARY();

    return (tests_failed == 0) ? 0 : 1;
}


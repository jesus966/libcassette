/**************************************************************************
 * @file    test_common.h
 * @brief   Test utilities for unit tests
 * @author  Jesus Fernandez Gamito
 * @date    03/02/2026
 *
 * @details
 * Common utilities and macros for unit tests
 *
 **************************************************************************/
#ifndef TEST_COMMON_H
#define TEST_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Test result counters. Defined in test_common.c so that every test
   executable shares one definition instead of each translation unit
   carrying its own unused copy. */
extern int tests_run;
extern int tests_passed;
extern int tests_failed;


/* Test assertion macros */
#define TEST_ASSERT(condition, message) \
    do { \
        tests_run++; \
        if (condition) { \
            tests_passed++; \
            printf("[PASS] %s\n", message); \
        } else { \
            tests_failed++; \
            printf("[FAIL] %s\n", message); \
            printf("       Failed at %s:%d\n", __FILE__, __LINE__); \
        } \
    } while (0)

#define TEST_ASSERT_EQUAL(expected, actual, message) \
    do { \
        tests_run++; \
        if ((expected) == (actual)) { \
            tests_passed++; \
            printf("[PASS] %s\n", message); \
        } else { \
            tests_failed++; \
            printf("[FAIL] %s\n", message); \
            printf("       Expected: %d, Got: %d\n", (int)(expected), \
                   (int)(actual)); \
            printf("       Failed at %s:%d\n", __FILE__, __LINE__); \
        } \
    } while (0)

#define TEST_ASSERT_NOT_NULL(ptr, message) \
    do { \
        tests_run++; \
        if ((ptr) != NULL) { \
            tests_passed++; \
            printf("[PASS] %s\n", message); \
        } else { \
            tests_failed++; \
            printf("[FAIL] %s\n", message); \
            printf("       Expected non-NULL pointer\n"); \
            printf("       Failed at %s:%d\n", __FILE__, __LINE__); \
        } \
    } while (0)

#define TEST_ASSERT_NULL(ptr, message) \
    do { \
        tests_run++; \
        if ((ptr) == NULL) { \
            tests_passed++; \
            printf("[PASS] %s\n", message); \
        } else { \
            tests_failed++; \
            printf("[FAIL] %s\n", message); \
            printf("       Expected NULL pointer\n"); \
            printf("       Failed at %s:%d\n", __FILE__, __LINE__); \
        } \
    } while (0)

/* Record an outcome directly.
   TEST_ASSERT(0, ...) and TEST_ASSERT(1, ...) express the same thing,
   but a literal condition makes one branch of the macro provably
   dead, which the compiler reports as unreachable code under -wx.
   These macros carry the identical intent without the dead branch. */
#define TEST_FAIL(message) \
    do { \
        tests_run++; \
        tests_failed++; \
        printf("[FAIL] %s\n", message); \
        printf("       Failed at %s:%d\n", __FILE__, __LINE__); \
    } while (0)

#define TEST_PASS(message) \
    do { \
        tests_run++; \
        tests_passed++; \
        printf("[PASS] %s\n", message); \
    } while (0)

/* Test summary */
#define TEST_SUMMARY() \
    do { \
        printf("\n========================================\n"); \
        printf("Tests run: %d\n", tests_run); \
        printf("Passed: %d\n", tests_passed); \
        if (tests_failed > 0) { \
            printf("Failed: %d\n", tests_failed); \
        } else { \
            printf("Failed: 0\n"); \
        } \
        printf("========================================\n"); \
    } while (0)

/* Test fixture helpers. Defined in test_common.c. */
#define TEST_TEMP_FILE "TESTTAPE.TMP"

void cleanup_temp_file(void);
int  create_test_file(const char *filename, const char *data,
                      size_t size);

#endif

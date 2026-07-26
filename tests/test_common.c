/**************************************************************************
 * @file    test_common.c
 * @brief   Shared state and fixture helpers for the unit tests
 * @author  Jesus Fernandez Gamito
 *
 * @details
 * Holds the single definition of the test counters and of the temporary
 * file helpers declared in test_common.h. Keeping them here, rather than
 * as static definitions inside the header, means no test executable
 * compiles a copy it never calls.
 *
 **************************************************************************/
#include "test_common.h"

int tests_run = 0;
int tests_passed = 0;
int tests_failed = 0;

void cleanup_temp_file(void) {
    remove(TEST_TEMP_FILE);
}

int create_test_file(const char *filename, const char *data, size_t size) {
    FILE *f = fopen(filename, "wb");
    if (f == NULL) return 0;

    if (fwrite(data, 1, size, f) != size) {
        fclose(f);
        return 0;
    }

    fclose(f);
    return 1;
}

/**************************************************************************
 * @file    motor.c
 * @brief   Tape motor control utility
 * @author  Jesus Fernandez Gamito
 * @date    03/02/2026
 * @version 1.0.0
 *
 * @details
 * Controls the cassette tape motor. Turns it on or off.
 * Silent operation - returns exit code only.
 *
 * @par Usage
 * @code{.sh}
 * motor on        - Turn motor on
 * motor off       - Turn motor off
 * motor /?        - Show help
 * @endcode
 *
 * @par Exit Codes
 * - 0 - Success
 * - 1 - Invalid arguments or help requested
 * - 2 - Hardware not found or unsupported
 *
 * @copyright Copyright (C) 2026 Jesus Fernandez Gamito
 * @copyright Licensed under the MIT License. See LICENSE file.
 **************************************************************************/
#include "tape.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static void print_usage(void) {
    printf("MOTOR - Cassette tape motor control utility\n\n");
    printf("Usage:\n");
    printf("  MOTOR ON         Turn motor on\n");
    printf("  MOTOR OFF        Turn motor off\n");
    printf("  MOTOR /?         Show this help\n\n");
    printf("Exit codes:\n");
    printf("  0 - Success\n");
    printf("  1 - Invalid arguments or help requested\n");
    printf("  2 - Hardware not found\n\n");
}

static void str_to_upper(char *str) {
    while (*str) {
        *str = (char)toupper((unsigned char)*str);
        str++;
    }
}

int main(int argc, char *argv[]) {
    tape_t *stream;
    char command[4];

    /* Check for help */
    if (argc == 2 && strcmp(argv[1], "/?") == 0) {
        print_usage();
        return 1;
    }

    /* Validate arguments */
    if (argc != 2) {
        return 1;
    }

    /* Convert to uppercase for case-insensitive comparison */
    if (strlen(argv[1]) > 3) {
        return 1;
    }
    strcpy(command, argv[1]);
    str_to_upper(command);

    /* Validate command */
    if (strcmp(command, "ON") != 0 && strcmp(command, "OFF") != 0) {
        return 1;
    }

    /* Open tape device (read mode is sufficient for motor control) */
    stream = tape_open(tape_device_ibm5150, "r", NULL);
    if (stream == NULL) {
        return 2;
    }

    /* Execute motor command */
    (strcmp(command, "ON") == 0)
                ? tape_motor_on(stream)
                : tape_motor_off(stream);

    /* Close stream */
    tape_close(stream);

    /* Return result */
    return 0;
}


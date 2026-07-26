/**************************************************************************
 * @file    tape_read.c
 * @brief   Read from tape example
 * @author  Jesus Fernandez Gamito
 * @date    03/02/2026
 * @version 1.0.0
 *
 * @details
 * Demonstrates continuous tape reading.
 * Loops until data is found, error occurs, or user presses key.
 *
 * @par Usage
 * @code{.sh}
 * taperead ibm5150 <bytes> <output filename>
 * taperead file <input file> <bytes> <output file>
 * @endcode
 *
 * @copyright Copyright (C) 2026 Jesus Fernandez Gamito
 * @copyright Licensed under the MIT License. See LICENSE file.
 **************************************************************************/
#include "tape.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <malloc.h>
#include <ctype.h>

static void print_usage(const char *progname) {
    printf("Usage:\n");
    printf("  %s <device> <bytes> <output filename>\n\n", progname);
    printf("Devices:\n");
    printf(" ibm5150               - IBM PC 5150 cassette (BIOS INT 15h)\n");
    printf(" file <input filename> - File emulation\n\n");
}

int main(int argc, char *argv[]) {
    tape_t *stream;
    tape_type device;
    tape_config config;
    size_t buffer_size;
    char *output_filename;
    unsigned char *buffer;
    size_t n;
    tape_error_t err = TAPE_SUCCESS;
    int attempt = 0;
    FILE *output_file = NULL;

    /* Validate arguments */
    if (argc < 4) {
        print_usage(argv[0]);
        return 1;
    }

    if (!argv[1] || argv[1][0] == '\0') {
        fprintf(stderr, "Error: Empty device name\n");
        print_usage(argv[0]);
        return 1;
    }

    /* Select device */
    if (strcmp(argv[1], "ibm5150") == 0) {
        device = tape_device_ibm5150;
        printf("Using IBM 5150 cassette device...\n");

        if (argc != 4) {
            print_usage(argv[0]);
            return 1;
        }

        /* Use long to safely parse size argument */
        {
            long size_long = atol(argv[2]);
            if (size_long <= 0) {
                fprintf(stderr, "Error: Invalid size\n");
                return 1;
            }
            if (size_long > (long)TAPE_DATA_MAX_SIZE) {
                fprintf(stderr,
                 "Error: Size too large (%ld bytes).\n"
                 "       Maximum: %u bytes (64 KB)\n",
                 size_long, (unsigned int)TAPE_DATA_MAX_SIZE);
                return 1;
            }
            buffer_size = (size_t)size_long;
        }
        output_filename = argv[3];

        config.ibm5150.tape_delay_ms = 1000;

    } else if (strcmp(argv[1], "file") == 0) {
        device = tape_device_file;

        if (argc != 5) {
            print_usage(argv[0]);
            return 1;
        }

        config.file.filename = argv[2];
        printf("Using file: %s\n", argv[2]);

        /* Use long to safely parse size argument */
        {
            long size_long = atol(argv[3]);
            if (size_long <= 0) {
                fprintf(stderr, "Error: Invalid size\n");
                return 1;
            }
            if (size_long > (long)TAPE_DATA_MAX_SIZE) {
                fprintf(stderr,
                 "Error: Size too large (%ld bytes).\n"
                 "       Maximum: %u bytes (64 KB)\n",
                 size_long, (unsigned int)TAPE_DATA_MAX_SIZE);
                return 1;
            }
            buffer_size = (size_t)size_long;
        }
        output_filename = argv[4];

        config.file.tape_delay_ms = 0;    /* No delay for files */

    } else {
        fprintf(stderr, "Error: Unknown device '%s'\n", argv[1]);
        print_usage(argv[0]);
        return 1;
    }

    /* Validate output filename */
    if (!output_filename || output_filename[0] == '\0') {
        fprintf(stderr, "Error: Empty output filename\n");
        return 1;
    }

    /* Allocate buffer - halloc is needed for sizes > 65503 */
    buffer = (unsigned char *)halloc(buffer_size, 1);
    if (!buffer) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        fprintf(stderr, "       Tried to allocate: %u bytes\n",
                (unsigned int)buffer_size);
        return 1;
    }

    /* Open output file */
    output_file = fopen(output_filename, "wb");
    if (output_file == NULL) {
        fprintf(stderr,
            "Error: Cannot open output file '%s'\n", output_filename);
        hfree(buffer);
        return 1;
    }

    /* Open tape */
    stream = tape_open(device, "r", &config);
    if (stream == NULL) {
        fprintf(stderr, "Error: Failed to open tape device\n");
        fprintf(stderr, "  (%s)\n",
                device == tape_device_ibm5150
                ? "No cassette hardware detected"
                : "File not found or access denied");
        hfree(buffer);
        fclose(output_file);
        return 1;
    }

    if (device == tape_device_ibm5150) {
        printf("Press PLAY on the cassette tape, then press ENTER...\n");
        getchar();
    }

    printf("Reading %u bytes per attempt... (Press any key to abort)\n\n",
           (unsigned int)buffer_size);

    /* Read loop */
    while (1) {
        attempt++;
        printf("Attempt %d: ", attempt);
        fflush(stdout);

        /* Check for any key */
        if (kbhit()) {
            getch();
            printf("\n[Aborting]\n");
            break;
        }

        /* Try to read */
        n = tape_read(buffer, 1, buffer_size, stream);
        err = tape_error(stream);

        if (n > 0 && err == TAPE_SUCCESS) {
            /* Data found - success! */
            printf("SUCCESS! Read %u bytes\n", (unsigned int)n);

            /* Write to output file */
            {
                size_t bytes_written = fwrite(buffer, 1, n, output_file);
                if (bytes_written != n) {
                    fprintf(stderr,
                     "Error: Failed to write to output file\n");
                    fprintf(stderr,
                     "       Expected %u bytes, wrote %u bytes\n",
                     (unsigned int)n, (unsigned int)bytes_written);
                    if (ferror(output_file)) {
                        fprintf(stderr,
                         "       File I/O error (disk full?)\n");
                    }
                    err = TAPE_ERR_SYSTEM;
                }
            }
            break;

        } else if (err == TAPE_ERR_TIMEOUT) {
            /* No data yet - keep trying */
            printf("No data (continuing...)\n");

        } else {
            /* Real error - stop */
            printf("ERROR!\n");
            switch (err) {
                case TAPE_ERR_CRC:
                    fprintf(stderr, "CRC error detected\n");
                    break;
                case TAPE_ERR_INVALID_DATA:
                    fprintf(stderr, "Invalid data while reading block\n");
                    break;
                default:
                    fprintf(stderr, "Unknown error: %d\n", err);
                    break;
            }
            break;
        }
    }

    /* Close stream */
    tape_close(stream);
    hfree(buffer);
    fclose(output_file);

    return err;
}

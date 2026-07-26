/**************************************************************************
 * @file    tape_wrt.c
 * @brief   Simple write example for libcassette
 * @author  Jesus Fernandez Gamito
 * @date    03/02/2026
 * @version 1.0.0
 *
 * @details
 * Writes a file to a tape device. File size must be < 64 KB.
 *
 * @par Usage
 * @code{.sh}
 * tapewrt ibm5150 data.dat       # Write to cassette
 * tapewrt file data.dat out.tap  # Write to out.tap
 * @endcode
 *
 * @copyright Copyright (C) 2026 Jesus Fernandez Gamito
 * @copyright Licensed under the MIT License. See LICENSE file.
 **************************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>
#include "tape.h"

#define FINISHED_SUCCESS     0
#define FINISHED_ERROR       (-1)

static void print_usage(const char *progname) {
    printf("Usage:\n");
    printf("  %s ibm5150 <file>     # Write <file> to cassette\n",
           progname);
    printf("  %s file <in> <out>    # Write <in> to <out>\n",
           progname);
}

int main(int argc, char *argv[]) {
    tape_t *stream;
    tape_config config;
    tape_type device;
    FILE *input_file;
    size_t file_size;
    unsigned char *buffer;
    size_t padded_size;
    size_t written;
    tape_error_t err;

    /* Parse command line */
    if (argc < 3) {
        print_usage(argv[0]);
        return FINISHED_ERROR;
    }

    if (strcmp(argv[1], "ibm5150") == 0) {
        device = tape_device_ibm5150;
        config.ibm5150.tape_delay_ms = 1000; /* 1 second motor spin-up */
        printf("Using IBM 5150 cassette device...\n");
        input_file = fopen(argv[2], "rb");
        if (!input_file) {
            fprintf(stderr, "Error: Cannot open input file %s\n", argv[2]);
            return FINISHED_ERROR;
        }
    } else if (strcmp(argv[1], "file") == 0) {
        if (argc < 4) {
            printf("Error: output filename required for file mode\n");
            print_usage(argv[0]);
            return FINISHED_ERROR;
        }
        device = tape_device_file;
        config.file.filename = argv[3];
        config.file.tape_delay_ms = 0; /* Default delay */
        printf("Using file: %s\n", argv[3]);
        input_file = fopen(argv[2], "rb");
        if (!input_file) {
            fprintf(stderr, "Error: Cannot open input file %s\n", argv[2]);
            return FINISHED_ERROR;
        }
    } else {
        printf("Error: unknown device '%s'\n", argv[1]);
        print_usage(argv[0]);
        return FINISHED_ERROR;
    }

    /* Get file size - use long to handle files > 64KB */
    {
        long file_size_long;
        long padded_size_long;

        fseek(input_file, 0, SEEK_END);
        file_size_long = ftell(input_file);
        fseek(input_file, 0, SEEK_SET);

        if (file_size_long < 0) {
            fprintf(stderr, "Error: Cannot determine file size\n");
            fclose(input_file);
            return FINISHED_ERROR;
        }

        if (file_size_long == 0) {
            fprintf(stderr, "Error: File is empty\n");
            fclose(input_file);
            return FINISHED_ERROR;
        }

        /* Check if file size itself exceeds maximum */
        if (file_size_long > (long)TAPE_DATA_MAX_SIZE) {
            fprintf(stderr,
             "Error: File too large (%ld bytes).\n"
             "       Maximum supported: %u bytes.\n",
            file_size_long, (unsigned int)TAPE_DATA_MAX_SIZE);
            fclose(input_file);
            return FINISHED_ERROR;
        }

        padded_size_long = ((file_size_long + TAPE_DATA_BLOCK_SIZE - 1) /
                            TAPE_DATA_BLOCK_SIZE) * TAPE_DATA_BLOCK_SIZE;

        if (padded_size_long > (long)TAPE_DATA_MAX_SIZE)
            padded_size_long = (long)TAPE_DATA_MAX_SIZE;

        file_size = (size_t)file_size_long;
        padded_size = (size_t)padded_size_long;
    }

    /* Allocate buffer - halloc is needed for sizes > 65503 */
    buffer = (unsigned char *)halloc(padded_size, 1);
    if (buffer == NULL) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        fprintf(stderr, "       Tried to allocate: %u bytes\n",
                (unsigned int)padded_size);
        fclose(input_file);
        return FINISHED_ERROR;
    }

    /* Read file and pad with 0x00 */
    {
        size_t bytes_read;

        printf("Reading %u bytes from file...\n",
               (unsigned int)file_size);
        bytes_read = fread(buffer, 1, file_size, input_file);

        if (bytes_read != file_size) {
            fprintf(stderr, "Error: %s\n",
                    feof(input_file) ? "Unexpected end of file" :
                    ferror(input_file) ? "File read error" :
                    "Incomplete read");
            fprintf(stderr,
             "       Expected %u bytes, got %u bytes\n",
             (unsigned int)file_size, (unsigned int)bytes_read);
            hfree(buffer);
            fclose(input_file);
            return FINISHED_ERROR;
        }

        /* Pad remaining bytes with 0x00 */
        if (padded_size > file_size) {
            printf("Padding %u bytes with zeros...\n",
                   (unsigned int)(padded_size - file_size));
            memset(buffer + file_size, 0x00,
                   padded_size - file_size);
        }

        fclose(input_file);
        printf("File loaded successfully\n");
    }

    /* Open tape device */
    stream = tape_open(device, "w", &config);
    if (stream == NULL) {
        fprintf(stderr, "Error: Cannot open tape device '%s'\n",
                argv[1]);
        fprintf(stderr, "Details: %s\n",
            device == tape_device_ibm5150
                ? "No cassette hardware detected.\n"
                  "         Check: 1) Running on real IBM 5150/PCjr\n"
                  "                2) BIOS supports INT 15h cassette"
                : "File access error (check path/permissions)");
        hfree(buffer);
        return FINISHED_ERROR;
    }
    printf("Tape device opened successfully\n");

    if (device == tape_device_ibm5150) {
        printf("Press REC and PLAY on the cassette tape, " \
            "then press ENTER...\n");
        getchar();
    }

    /* Write buffer */
    printf("Writing to tape: %u bytes\n", (unsigned int)file_size);
    written = tape_write(buffer, 1, padded_size, stream);

    if (written < padded_size) {
        err = tape_error(stream);
        fprintf(stderr, "Error: Write failed\n");
        fprintf(stderr, "       Error code: %d\n", err);
        fprintf(stderr, "       Bytes written: %u of %u\n",
                (unsigned int)written, (unsigned int)padded_size);
        fprintf(stderr, "       %s\n",
                written == 0
                ? "No data written - check disk"
                : "Partial write - possible disk full or I/O error");

        tape_close(stream);
        hfree(buffer);
        return FINISHED_ERROR;
    }

    printf("Success! Wrote %u bytes\n",
           (unsigned int)file_size);

    /* Close tape */
    tape_close(stream);
    hfree(buffer);
    return FINISHED_SUCCESS;
}


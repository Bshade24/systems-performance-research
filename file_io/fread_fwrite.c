
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#define BUFFER_SIZE 4096

double get_time(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

int main(int argc, char *argv[]) {

    size_t file_size = 10 * 1024 * 1024;

    if (argc > 1) {
        char *end;
        unsigned long long value = strtoull(argv[1], &end, 10);

        if (*argv[1] == '\0' || *end != '\0' ||
            value == 0 || value > (size_t)-1) {
            fprintf(stderr, "Invalid file size\n");
            return 1;
        }

        file_size = (size_t)value;
    }

    char *buffer = malloc(BUFFER_SIZE);
    char *read_buffer = malloc(BUFFER_SIZE);

    if (!buffer || !read_buffer) {
        perror("malloc");
        free(buffer);
        free(read_buffer);
        return 1;
    }

    memset(buffer, 'A', BUFFER_SIZE);

    const char *filename = "file_io/buffered_test.dat";

    // Buffered writing experiment
    FILE *fp = fopen(filename, "wb");

    if (!fp) {
        perror("fopen");
        free(buffer);
        free(read_buffer);
        return 1;
    }

    size_t total_written = 0;
    double write_start = get_time();

    while (total_written < file_size) {
        size_t remaining = file_size - total_written;
        size_t chunk = remaining < BUFFER_SIZE ?
                       remaining : BUFFER_SIZE;

        size_t n = fwrite(buffer, 1, chunk, fp);

        if (n == 0) {
            fprintf(stderr, "fwrite failed\n");
            fclose(fp);
            free(buffer);
            free(read_buffer);
            return 1;
        }

        total_written += n;
    }

    if (fclose(fp) != 0) {
        perror("fclose");
        free(buffer);
        free(read_buffer);
        return 1;
    }

    double write_end = get_time();

    // Buffered reading experiment
    fp = fopen(filename, "rb");

    if (!fp) {
        perror("fopen for reading");
        free(buffer);
        free(read_buffer);
        return 1;
    }

    size_t total_read = 0;
    double read_start = get_time();

    while (total_read < file_size) {
        size_t remaining = file_size - total_read;
        size_t chunk = remaining < BUFFER_SIZE ?
                       remaining : BUFFER_SIZE;

        size_t n = fread(read_buffer, 1, chunk, fp);

        if (n == 0) {
            if (ferror(fp))
                perror("fread");
            else
                fprintf(stderr, "Unexpected end of file\n");

            fclose(fp);
            free(buffer);
            free(read_buffer);
            return 1;
        }

        total_read += n;
    }

    double read_end = get_time();

    fclose(fp);

    printf("\n--- Buffered I/O Benchmark ---\n");
    printf("File size:       %zu bytes\n", file_size);
    printf("Buffer size:     %d bytes\n", BUFFER_SIZE);
    printf("Bytes written:   %zu\n", total_written);
    printf("Bytes read:      %zu\n", total_read);

    printf("Write time:      %.6f seconds\n",
           write_end - write_start);

    printf("Read time:       %.6f seconds\n",
           read_end - read_start);

    printf("Write throughput: %.2f MB/s\n",
           (file_size / 1048576.0) /
           (write_end - write_start));

    printf("Read throughput: %.2f MB/s\n",
           (file_size / 1048576.0) /
           (read_end - read_start));

    free(buffer);
    free(read_buffer);

    return 0;
}

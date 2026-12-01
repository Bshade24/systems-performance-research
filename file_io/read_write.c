
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>

#define BUFFER_SIZE 4096

double get_time(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    return ts.tv_sec + ts.tv_nsec / 1e9;
}

int main(int argc, char *argv[]) {

    size_t file_size = 10 * 1024 * 1024; // Default: 10 MB

    if (argc > 1) {
        char *end;
        unsigned long long value = strtoull(argv[1], &end, 10);

        if (*argv[1] == '\0' || *end != '\0' ||
            value == 0 || value > SIZE_MAX) {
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

    const char *filename = "file_io/testfile.dat";

    // Writing experiment
    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (fd == -1) {
        perror("open");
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

        ssize_t n = write(fd, buffer, chunk);

        if (n < 0) {
            if (errno == EINTR) continue;
            perror("write");
            close(fd);
            free(buffer);
            free(read_buffer);
            return 1;
        }

        if (n == 0) {
            fprintf(stderr, "Write made no progress\n");
            close(fd);
            free(buffer);
            free(read_buffer);
            return 1;
        }

        total_written += (size_t)n;
    }

    double write_end = get_time();

    if (close(fd) == -1) {
        perror("close");
        free(buffer);
        free(read_buffer);
        return 1;
    }

    // Reading experiment
    fd = open(filename, O_RDONLY);

    if (fd == -1) {
        perror("open for reading");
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

        ssize_t n = read(fd, read_buffer, chunk);

        if (n < 0) {
            if (errno == EINTR) continue;
            perror("read");
            close(fd);
            free(buffer);
            free(read_buffer);
            return 1;
        }

        if (n == 0) {
            fprintf(stderr, "Unexpected end of file\n");
            close(fd);
            free(buffer);
            free(read_buffer);
            return 1;
        }

        total_read += (size_t)n;
    }

    double read_end = get_time();

    close(fd);

    printf("\n--- Unbuffered I/O Benchmark ---\n");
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

    printf("Read throughput:  %.2f MB/s\n",
           (file_size / 1048576.0) /
           (read_end - read_start));

    free(buffer);
    free(read_buffer);

    return 0;
}

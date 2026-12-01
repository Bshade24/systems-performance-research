
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <time.h>
#include <string.h>
#include <stdint.h>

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
            value == 0 || value > SIZE_MAX) {
            fprintf(stderr, "Invalid file size\n");
            return 1;
        }

        file_size = (size_t)value;
    }

    const char *filename = "file_io/mmap_test.dat";

    // Create the file with the required size
    int fd = open(filename, O_RDWR | O_CREAT | O_TRUNC, 0644);

    if (fd == -1) {
        perror("open");
        return 1;
    }

    if (ftruncate(fd, (off_t)file_size) == -1) {
        perror("ftruncate");
        close(fd);
        return 1;
    }

    // Memory-mapped writing
    double write_start = get_time();

    char *mapped = mmap(NULL, file_size,
                       PROT_READ | PROT_WRITE,
                       MAP_SHARED, fd, 0);

    if (mapped == MAP_FAILED) {
        perror("mmap");
        close(fd);
        return 1;
    }

    memset(mapped, 'A', file_size);

    if (msync(mapped, file_size, MS_SYNC) == -1) {
        perror("msync");
        munmap(mapped, file_size);
        close(fd);
        return 1;
    }

    double write_end = get_time();

    munmap(mapped, file_size);

    // Memory-mapped reading
    double read_start = get_time();

    mapped = mmap(NULL, file_size,
                  PROT_READ, MAP_SHARED, fd, 0);

    if (mapped == MAP_FAILED) {
        perror("mmap for reading");
        close(fd);
        return 1;
    }

    // Touch every byte to ensure the mapped data is accessed.
    volatile unsigned long checksum = 0;

    for (size_t i = 0; i < file_size; i++) {
        checksum += (unsigned char)mapped[i];
    }

    double read_end = get_time();

    munmap(mapped, file_size);
    close(fd);

    printf("\n--- Memory-Mapped I/O Benchmark ---\n");
    printf("File size:       %zu bytes\n", file_size);
    printf("Bytes written:   %zu\n", file_size);
    printf("Bytes read:      %zu\n", file_size);
    printf("Checksum:        %lu\n", checksum);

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

    return 0;
}

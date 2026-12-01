
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/sendfile.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <stdint.h>
#include <errno.h>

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

    const char *filename = "file_io/sendfile_test.dat";

    int fd = open(filename, O_RDWR | O_CREAT | O_TRUNC, 0644);

    if (fd == -1) {
        perror("open");
        return 1;
    }

    // Prepare a test file containing 'A' bytes.
    if (ftruncate(fd, (off_t)file_size) == -1) {
        perror("ftruncate");
        close(fd);
        return 1;
    }

    char buffer[4096] = {0};
    for (size_t i = 0; i < sizeof(buffer); i++)
        buffer[i] = 'A';

    size_t written = 0;

    while (written < file_size) {
        size_t chunk = file_size - written;
        if (chunk > sizeof(buffer))
            chunk = sizeof(buffer);

        ssize_t n = pwrite(fd, buffer, chunk, (off_t)written);

        if (n < 0) {
            if (errno == EINTR)
                continue;
            perror("pwrite");
            close(fd);
            return 1;
        }

        if (n == 0) {
            fprintf(stderr, "No write progress\n");
            close(fd);
            return 1;
        }

        written += (size_t)n;
    }

    int sockets[2];

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == -1) {
        perror("socketpair");
        close(fd);
        return 1;
    }

    // Increase socket buffer capacity when supported.
    int socket_buffer = 1024 * 1024;
    setsockopt(sockets[0], SOL_SOCKET, SO_SNDBUF,
               &socket_buffer, sizeof(socket_buffer));

    setsockopt(sockets[1], SOL_SOCKET, SO_RCVBUF,
               &socket_buffer, sizeof(socket_buffer));

    pid_t child = fork();

    if (child == -1) {
        perror("fork");
        close(fd);
        close(sockets[0]);
        close(sockets[1]);
        return 1;
    }

    if (child == 0) {
        close(sockets[0]);
        close(fd);

        size_t received = 0;
        char receive_buffer[16384];

        while (received < file_size) {
            size_t remaining = file_size - received;
            size_t chunk = remaining < sizeof(receive_buffer)
                           ? remaining : sizeof(receive_buffer);

            ssize_t n = read(sockets[1], receive_buffer, chunk);

            if (n < 0) {
                if (errno == EINTR)
                    continue;
                perror("socket read");
                _exit(1);
            }

            if (n == 0)
                break;

            received += (size_t)n;
        }

        close(sockets[1]);
        _exit(received == file_size ? 0 : 1);
    }

    close(sockets[1]);

    off_t offset = 0;
    size_t transferred = 0;

    double start = get_time();

    while (transferred < file_size) {
        size_t remaining = file_size - transferred;

        ssize_t n = sendfile(sockets[0], fd, &offset, remaining);

        if (n < 0) {
            if (errno == EINTR)
                continue;
            perror("sendfile");
            break;
        }

        if (n == 0)
            break;

        transferred += (size_t)n;
    }

    double end = get_time();

    close(sockets[0]);
    close(fd);

    int status;
    waitpid(child, &status, 0);

    printf("\n--- Zero-Copy sendfile Benchmark ---\n");
    printf("File size:       %zu bytes\n", file_size);
    printf("Bytes transferred: %zu\n", transferred);
    printf("Transfer time:   %.6f seconds\n", end - start);

    if (transferred > 0 && WIFEXITED(status) &&
        WEXITSTATUS(status) == 0) {
        printf("Throughput:      %.2f MB/s\n",
               (transferred / 1048576.0) / (end - start));
        printf("Transfer verified successfully.\n");
    } else {
        fprintf(stderr, "Transfer verification failed.\n");
        return 1;
    }

    return 0;
}

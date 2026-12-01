
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>
#include <errno.h>

#define TRIALS 30

double get_time(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return ts.tv_sec + ts.tv_nsec / 1e9;
}

int main(void) {

    double total_time = 0;

    printf("\n--- fork() + exec() Benchmark ---\n");
    printf("Number of trials: %d\n\n", TRIALS);

    for (int i = 0; i < TRIALS; i++) {

        double start = get_time();

        pid_t pid = fork();

        if (pid < 0) {
            perror("fork");
            return 1;
        }

        if (pid == 0) {

            char *args[] = {"child", NULL};

            execv("./process_creation/child", args);

            perror("execv");
            _exit(127);
        }

        int status;

        while (waitpid(pid, &status, 0) == -1) {
            if (errno != EINTR) {
                perror("waitpid");
                return 1;
            }
        }

        double end = get_time();

        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            fprintf(stderr, "Child process failed\n");
            return 1;
        }

        double elapsed = end - start;

        total_time += elapsed;

        printf("Trial %2d: %.6f ms\n",
               i + 1, elapsed * 1000);
    }

    printf("\nAverage process time: %.6f ms\n",
           (total_time / TRIALS) * 1000);

    return 0;
}

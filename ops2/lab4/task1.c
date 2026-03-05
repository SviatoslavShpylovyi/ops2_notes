#define _GNU_SOURCE
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>
#define FILE_NAME "./Read"
#define SHM_NAME "/char_count_shm"

typedef struct {
    int letters[256];
    pthread_mutex_t mutex;
} shared_data_t;

volatile sig_atomic_t failure_flag = 0;

void sigchld_handler(int signum) {
    int saved_errno = errno;
    int status;
    pid_t pid;

    // Non-blocking wait for all dead children
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        if (WIFSIGNALED(status)) {
            fprintf(stderr, "Child %d killed by signal %d\n", pid, WTERMSIG(status));
            failure_flag = 1;
        } else if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
            fprintf(stderr, "Child %d exited with error %d\n", pid, WEXITSTATUS(status));
            failure_flag = 1;
        }
    }
    errno = saved_errno;
}

shared_data_t* create_shared_memory() {
    int shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("shm_open");
        exit(EXIT_FAILURE);
    }

    if (ftruncate(shm_fd, sizeof(shared_data_t)) == -1) {
        perror("ftruncate");
        exit(EXIT_FAILURE);
    }

    shared_data_t* data = mmap(NULL, sizeof(shared_data_t),
                               PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (data == MAP_FAILED) {
        perror("mmap");
        exit(EXIT_FAILURE);
    }

    memset(data->letters, 0, sizeof(data->letters));

    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    pthread_mutex_init(&data->mutex, &attr);

    return data;
}

void child_process(int id, int N, off_t file_size) {
    shared_data_t* data;
    int shm_fd = shm_open(SHM_NAME, O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("child shm_open");
        exit(EXIT_FAILURE);
    }

    data = mmap(NULL, sizeof(shared_data_t), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (data == MAP_FAILED) {
        perror("child mmap");
        exit(EXIT_FAILURE);
    }

    int fd = open(FILE_NAME, O_RDONLY);
    if (fd == -1) {
        perror("file open");
        exit(EXIT_FAILURE);
    }

    char* map = mmap(NULL, file_size, PROT_READ, MAP_SHARED, fd, 0);
    if (map == MAP_FAILED) {
        perror("file mmap");
        close(fd);
        exit(EXIT_FAILURE);
    }

    off_t chunk = file_size / N;
    off_t start = id * chunk;
    off_t end = (id == N - 1) ? file_size : start + chunk;

    for (off_t i = start; i < end; i++) {
        unsigned char c = map[i];
        if (c != '\n' && c != '\t') {
            pthread_mutex_lock(&data->mutex);
            data->letters[c]++;
            pthread_mutex_unlock(&data->mutex);
        }
    }

    munmap(map, file_size);
    close(fd);

    // Simulate failure with 3% chance
    srand(getpid());
    if ((rand() % 100) < 3) {
        fprintf(stderr, "Child %d simulating crash...\n", getpid());
        abort();
    }

    munmap(data, sizeof(shared_data_t));
    close(shm_fd);
    exit(EXIT_SUCCESS);
}

void print_letters(int* letters) {
    for (int i = 0; i < 256; i++) {
        if (letters[i] > 0) {
            printf("%c - %d\n", i, letters[i]);
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <num_processes>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int N = atoi(argv[1]);
    if (N <= 0) {
        fprintf(stderr, "N must be > 0\n");
        exit(EXIT_FAILURE);
    }

    // Register signal handler
    struct sigaction sa;
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    if (sigaction(SIGCHLD, &sa, NULL) == -1) {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }

    // File stat
    struct stat st;
    if (stat(FILE_NAME, &st) == -1) {
        perror("stat");
        exit(EXIT_FAILURE);
    }

    shared_data_t* data = create_shared_memory();

    // Fork children
    for (int i = 0; i < N; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            child_process(i, N, st.st_size);
        } else if (pid < 0) {
            perror("fork");
            exit(EXIT_FAILURE);
        }
    }

    // Wait for all children
    for (int i = 0; i < N; i++) {
        wait(NULL); // real handling is in SIGCHLD
    }

    // Final output
    if (failure_flag) {
        fprintf(stderr, "Computation failed due to child process error.\n");
    } else {
        print_letters(data->letters);
    }

    pthread_mutex_destroy(&data->mutex);
    munmap(data, sizeof(shared_data_t));
    shm_unlink(SHM_NAME);

    return 0;
}

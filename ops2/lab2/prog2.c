#define _GNU_SOURCE
#include <errno.h>
#include <mqueue.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>

#define LIFE_SPAN 10
#define MAX_NUM 10

typedef struct timespec timespec_t;

#define ERR(source) \
    (fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), perror(source), kill(0, SIGKILL), exit(EXIT_FAILURE))

void usage() {
    printf("Usage: ./chinese_whispers <P> <T1> <T2>\n");
    printf("Where:\n");
    printf("  <P>    : The number of participants (0 <= P <= 100)\n");
    printf("  <T1>   : The maximum delay time before a child can pass the word (100 <= T1 < T2 <= 6000)\n");
    printf("  <T2>   : The maximum delay time before the coordinator can start the game and after each round (T1 < T2 <= 6000)\n");
    printf("\n");
}

void msleep(unsigned int milisec) {
    time_t sec = (int)(milisec / 1000);
    milisec = milisec - (sec * 1000);
    timespec_t req = {0};
    req.tv_sec = sec;
    req.tv_nsec = milisec * 1000000L;
    if (nanosleep(&req, &req))
        ERR("nanosleep");
}

void child_work(int T1, int T2, char* name, int id ) {
    srand(getpid());
    printf("[%d] {%s} has joined the game id {%d}!\n", getpid(), name,id);
    int wait = rand() % (T2 - T1 + 1) + T1;
    msleep(wait);
    printf("[%d] {%s} has left the game!\n", getpid(), name);
}

void create_children(int n, int T1, int T2, char **names) {
    for (int i = 0; i < n; i++) {
        switch (fork()) {
            case 0:
                child_work(T1, T2, names[i], i);
                exit(EXIT_SUCCESS);
            case -1:
                ERR("fork");
        }
    }
}

int main(int argc, char **argv) {
    if (argc != 4) {
        usage();
        return 1;
    }

    int n = atoi(argv[1]);
    int T1 = atoi(argv[2]);
    int T2 = atoi(argv[3]);

    if (n < 1 || n > 100) {
        usage();
        return 1;
    }
    if (T1 < 100 || T1 > 6000 || T2 < 100 || T2 > 6000) {
        usage();
        return 1;
    }
    if (T1 > T2) {
        usage();
        return 1;
    }

    // Open the names file and read its content
    int fd = open("Names.txt", O_RDONLY);
    if (fd == -1) {
        perror("open");
        return 1;
    }

    char buff[256];  // Adjust the buffer size
    ssize_t bytes_read = read(fd, buff, sizeof(buff) - 1);  // Read the file content
    if (bytes_read == -1) {
        perror("read");
        close(fd);
        return 1;
    }
    buff[bytes_read] = '\0';  // Null-terminate the string

    close(fd);  // Close the file after reading

    // Allocate memory for names
    char **names = malloc(n * sizeof(char*));
    if (!names) {
        perror("malloc");
        return 1;
    }

    // Extract names from the buffer
    char *name = strtok(buff, "\n");
    int name_count = 0;
    while (name != NULL && name_count < n) {
        names[name_count] = strdup(name);  // Allocate memory for each name
        if (!names[name_count]) {
            perror("strdup");
            return 1;
        }
        name_count++;
        name = strtok(NULL, "\n");
    }

    // If there are more names than expected, ignore them
    if (name_count < n) {
        printf("Fewer names in file than expected: %d < %d\n", name_count, n);
    }

    // Create children
    create_children(n, T1, T2, names);

    // Free the allocated memory for names
    for (int i = 0; i < name_count; i++) {
        free(names[i]);
    }
    free(names);
    while(wait(NULL)>0){
        ;
    }
    return 0;
}

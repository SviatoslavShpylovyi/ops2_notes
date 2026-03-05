#define _GNU_SOURCE
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define ERR(source) \
    (fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), perror(source), kill(0, SIGKILL), exit(EXIT_FAILURE))

void child_work(int readpipfd, int writepipfd2) {
    printf("Hello, I am process %d with descriptors %d, %d\n", getpid(), readpipfd, writepipfd2);
    int num;
    srand(getpid());

    while (1) {
        int res = read(readpipfd, &num, sizeof(int));
        if (res == 0) {  // Pipe closed, exit
            printf("Process %d detected closed pipe. Exiting...\n", getpid());
            break;
        }
        if (res < 0) {
            perror("read");
            break;
        }

        if (num <= 0) {  // Stop condition
            printf("Process %d received 0, terminating...\n", getpid());
            break;
        }

        printf("I (%d) read number %d\n", getpid(), num);
        num = num + ((rand() % 21) - 10);

        if (write(writepipfd2, &num, sizeof(int)) < 0) {
            perror("write");
            break;
        }
    }

    close(readpipfd);
    close(writepipfd2);
    exit(EXIT_SUCCESS);
}

void pipes_and_children() {
    int pipfd[2], pipfd2[2], pipfd3[2];
    
    if (pipe(pipfd) == -1 || pipe(pipfd2) == -1 || pipe(pipfd3) == -1) {
        ERR("pipe()");
    }

    int res = fork();
    if (res == 0) {  // First child
        close(pipfd[1]);
        close(pipfd2[0]);
        close(pipfd3[0]);
        close(pipfd3[1]);
        child_work(pipfd[0], pipfd2[1]);
    }
    if (res == -1) {
        ERR("fork()");
    }

    res = fork();
    if (res == 0) {  // Second child
        close(pipfd3[0]);
        close(pipfd2[1]);
        close(pipfd[0]);
        close(pipfd[1]);
        child_work(pipfd2[0], pipfd3[1]);
    }
    if (res == -1) {
        ERR("fork()");
    }

    // Parent process
    printf("I am the parent process with descriptors %d (write to child1) and %d (read from child2)\n", pipfd[1], pipfd3[0]);

    close(pipfd[0]);  // Close unused read end
    close(pipfd2[0]);
    close(pipfd2[1]);
    close(pipfd3[1]);  // Close unused write end

    int num = 1;  // Start with 1
    for (;;) {  // Run for a few iterations
        if (write(pipfd[1], &num, sizeof(int)) < 0) {
            perror("write to child1");
            break;
        }

        if (read(pipfd3[0], &num, sizeof(int)) <= 0) {  // Detect pipe closed
            printf("Parent detected pipe closed. Stopping...\n");
            break;
        }

        printf("Parent received number: %d\n", num);
        if(num <=0){
            close(pipfd[1]);
            close(pipfd3[0]);
        }
    }

    // Send stop signal (0)
    num = 0;
    write(pipfd[1], &num, sizeof(int));

    // Close pipes
    //close(pipfd[1]);
    //close(pipfd3[0]);

    // Wait for children
    for (int i = 0; i < 2; i++) {
        wait(NULL);
    }

    printf("Parent exiting...\n");
}

int main(int argc, char** argv) {
    pipes_and_children();
    return EXIT_SUCCESS;
}

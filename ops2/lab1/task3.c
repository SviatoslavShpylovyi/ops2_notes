#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define ERR(source) \
    (fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), perror(source), kill(0, SIGKILL), exit(EXIT_FAILURE))

void msleep(int millisec) {
    struct timespec tt;
    tt.tv_sec = millisec / 1000;
    tt.tv_nsec = (millisec % 1000) * 1000000;
    while (nanosleep(&tt, &tt) == -1) {
    }
}

void child_work(int readfd, int writefd) {
    printf("[Child %d] Started\n", getpid());
    char buffer[4];
    int ret =read(readfd, buffer, 4);
    if (ret > 0){
        printf("present\n");
    }
    printf("%s\n", buffer);
    char response[2];
    snprintf(response, sizeof(response), "M");
    write(writefd,response, sizeof(response));
}

void parent_work(int* list, int readfd, int writefd[][2], int std_num) {
    msleep(10);
    char msg[4] = "hel";
    for(int i = 0; i<std_num; i++){
        printf("%d, - Present?\n", list[i]);
        write(writefd[i][1], msg, sizeof(msg));
        msleep(10);

    }
    char buffer[4];
    while (read(readfd, buffer, 4) > 0) {
        printf("%s", buffer);
    }
    //close(shared_pipe[0]);
}

void create_children(int n) {
    int pipes[n][2];
    for(int i = 0; i<n; i++){
        pipe(pipes[i]);
    }  // Pipes for teacher-student communication
    int shared_pipe[2];
    pipe(shared_pipe); // pipe for writing to the teacher
    int list[n];
    int ret;
    for(int i =0; i<n; i++){
        ret = fork();
        if(ret ==0){
            close(shared_pipe[0]);
            //close(pipes[i][0]);
            close(pipes[i][1]);
                
            
            child_work(pipes[i][0], shared_pipe[1]);
            close(pipes[i][0]);
            close(shared_pipe[1]);
            exit(EXIT_SUCCESS);
        }
        if(ret>0){
            list[i]=ret;
        }
        if(ret<0){
            ERR("fork()");
        }
    } 
    for(int i =0; i<n; i++){
        close(pipes[i][0]);
        close(shared_pipe[1]);
    }
    parent_work(list,shared_pipe[0],pipes, n );
}

int main(int argc, char** argv) {
    if (argc != 3) {
        printf("ERROR\n");
        exit(EXIT_FAILURE);
    }
    int n = atoi(argv[1]);
    int k = atoi(argv[2]);
    if (n < 3 || n > 29 || k < 3 || k > 9) {
        printf("wrong input\n");
        exit(EXIT_FAILURE);
    }
    create_children(n);
}

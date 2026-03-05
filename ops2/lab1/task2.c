#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include<sys/wait.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdbool.h>

#define max(a,b) \
({ __typeof__ (a) _a = (a); \
    __typeof__ (b) _b = (b); \
  _a > _b ? _a : _b; })
#define MSG_SIZE (PIPE_BUF - sizeof(pid_t))
#define ERR(source) (perror(source), fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), exit(EXIT_FAILURE))
void child_work(int wrfd, int rfd, int id, int N){
    srand(getpid());
    //usleep(500);
    printf("hello_from process %d\n", id);
    int ret;
    char msg[16];
    for(int i =0; i< N; i++){
        int rnd = rand()%100;
        if(rnd<105){
            printf(" I am leaving %d\n", id );
            close(rfd);
            close(wrfd);
            exit(EXIT_SUCCESS);
        }
        int num = rand()%N+1;
        memset(msg,0,16 );
        memcpy(msg, &num, sizeof(num));
        ret = write(wrfd, msg, 16);
        if(ret==-1){
            ERR("write");
        }
        if(ret == 0){
            printf("the pipe is closed or stopped it's work\n");
            exit(EXIT_SUCCESS);
        }
        ret= read(rfd, msg, 16);
        if(ret==-1){
            ERR("write");
        }
        if(ret == 0){
            printf("the pipe is closed or stopped it's work\n");
            exit(EXIT_SUCCESS);
        }
      //  printf("%s\n", msg);
    }
    
    close(rfd);
    close(wrfd);
    exit(EXIT_SUCCESS);
}
int calculate_max(int N , int* arr, bool* left){
    int max_value =-15;
    for(int i =0; i<N; i++){
        if(left[i]!=false){
            max_value = max(max_value,arr[i]);
        }
    } 
    return max_value;

}
void parent_work(int** pipes, int N, int M) {
    int ret;
    char buf[16];
    int result[N];
    int player_points[N];
    bool left[N];
    bool processed[N];  // Flag to track which players have been processed in this round
    for(int i = 0; i<N; i++){
        result[i] =0;

    }
    memset(player_points, 0, sizeof(player_points));
    memset(processed, 0, sizeof(processed));  // Initialize all players as unprocessed
    for (int i = 0; i < N; i++) {
        left[i] = true;  // Mark all players as still in the game initially
    }

    // Set pipes to non-blocking mode
    for (int i = 0; i < N; i++) {
        fcntl(pipes[i][0], F_SETFL, O_NONBLOCK);
    }

    for (int k = 0; k < M; k++) {
        // Reset processed flags at the start of each round
        memset(processed, 0, sizeof(processed));

        for (int i = 0; i < N; i++) {
            // Skip players who have left
            if (!left[i]) {
                continue;  // Skip processing this player
            }

            ret = read(pipes[i][0], buf, 16);
            printf("ret is %d , %d errno \n", ret, errno);
            if (ret == 0) {
                // Player has left, so mark them as not left and set points to 0
                printf("The player %d has left\n", i);
                player_points[i] = 0;
                left[i] = false;  // Mark player as left
                continue;  // Skip to the next player
            }

            if (ret == -1) {
                if (errno == EPIPE) {
                    // Player's pipe is closed, mark as left
                    printf("Player %d's pipe closed\n", i);
                    left[i] = false;
                } else if (errno == EAGAIN) {
                    // No data, so we retry reading from this player in the next iteration
                    continue;
                } else {
                    ERR("read");
                }
            } else {
                // Data received, process it
                int num = 0;
                memcpy(&num, buf, sizeof(num));
                printf("Received number %d from player %d\n", num, i);
                result[i] = num;
                processed[i] = true;  // Mark this player as processed
            }
        }

        // Determine the maximum value
        int max = calculate_max(N, result, left);
        printf("Max point is %d\n", max);

        // Award points to players who reached the max score
        for (int i = 0; i < N; i++) {
            if (result[i] == max && left[i]) {  // Only award points if player is still in the game
                player_points[i] += N;
                printf("Player %d won the round\n", i);
            }
        }

        // Send the message to all players for the new round
        memset(buf, 0, 16);
        memcpy(buf, "new_round\n", 10);
        for (int i = 0; i < N; i++) {
            if (left[i]) {  // Only send the message to players still in the game
                ret = write(pipes[i][3], buf, 16);
                if (ret <= 0) {
                    printf("Error in sending message to player %d\n", i);
                    exit(EXIT_FAILURE);
                }
            }
        }

        // Optional: Sleep or add a delay between rounds if needed
    }

    // Wait for all child processes to finish
    for (int i = 0; i < N; i++) {
        wait(NULL);
    }

    // Print final scores
    printf("The final score: \n");
    for (int i = 0; i < N; i++) {
        printf("Player %d with score: %d\n", i, player_points[i]);
    }
}

void create_pipes(int N,int M){
    //when creating I have 2 pipes per player which means the total of 4 spaces per each plate
    int ** pipes = calloc(N, sizeof(int*));
    if(pipes == NULL){
        ERR("calloc");
    }
    for(int i =0; i< N; i++){
        if((pipes[i] = calloc(4, sizeof(int)))==NULL)
            ERR("calloc");
    }
    for(int i =0; i<N; i++){
        pipe(&pipes[i][0]);
        pipe(&pipes[i][2]);
    }
    for(int i = 0; i< N; i++){
        int ret =fork();
        if(ret == 0){
            for(int j =0; j<N;j++){
                if(i!=j){
                    close(pipes[j][0]);
                    close(pipes[j][1]);
                    close(pipes[j][2]);
                    close(pipes[j][3]);

                }
            }
            close(pipes[i][0]); // close the read_end
            close(pipes[i][3]); // close the write end
            child_work(pipes[i][1],pipes[i][2], i, M);
            return;
        }
        if(ret==-1){
            ERR("fork");
        }
    }
    printf(" I AM THE SERVER \n");
    parent_work(pipes, N, M);
    
    
    for(int i =0; i<N; i++){
        close(pipes[i][0]);
        close(pipes[i][1]);
        close(pipes[i][2]);
        close(pipes[i][3]);


    }
    for(int i =0; i< N; i++){
        free(pipes[i]);
    }
    free(pipes);




}
int main(int argc, char**argv){
   if(argc!=3){
    printf("USAGE : 2<=N<=5 and 5<=M<=10");
    exit(EXIT_FAILURE);
   }
   int N = atoi(argv[1]);
   int M = atoi(argv[2]);
   if(N<2 || N> 5 || M<5 || M>10){
    printf("USAGE : 2<=N<=5 and 5<=M<=10");
    exit(EXIT_FAILURE);
   }
   create_pipes(N, M);

}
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
void Dealer(int writefd, int read_fd[][2], int N, int *pids){
    int counter =0;
    char msg[16];
    int ret;
    int lucky_num; 
    srand(getpid());
   // sleep(1);
    while(N>0){
        counter=0;
        while(counter<N){
            ret = read(read_fd[counter][0], msg, sizeof(msg) );
            if(ret ==0){
                sleep(1);
                printf("player [%d], exited\n", pids[counter]);
                close(read_fd[counter][0]);
                waitpid(pids[counter], NULL, 0);
                for (int i = counter; i < N - 1; i++) {
                    pids[i] = pids[i + 1];
                    read_fd[i][0] = read_fd[i + 1][0];
                }
                N--;
                continue;
               // exit(EXIT_SUCCESS);
            }
            if(ret==-1 && errno ==EAGAIN){
                msleep(30);
                ERR("read");
                continue;
            }
            else{
                int bet;
                memcpy(&bet, msg, sizeof(int)); 
                printf("Dealer: [%d] placed [%d] on [%d]\n", pids[counter], 35, bet);
                counter++;
            }
    
        }
        counter = 0;
        lucky_num = rand()%36;
        memcpy(msg, &lucky_num, sizeof(lucky_num));
        for(int i = 0; i<N; i++){
            ret =write(writefd, msg, sizeof(msg));
            if(ret<=0){
                printf("error in writing\n");
                exit(EXIT_FAILURE);
            }
            else{
                printf("the lucky number is %d\n", lucky_num);
               // break;
            }
        }
    }
    printf("GG\n");
    close(writefd);

}
void child_work(int M, int writefd, int readfd){
   // sleep(1);
    printf(" [%d]: I have [%d] and I'm going to play roulette,\n",getpid(), M );
    srand(getpid());
    char msg[16];
    int num;
    int ret;
    msleep(30);
    while(M>0){
    while(1){
        num = rand()%36;
        memset(msg,0,16);
        memcpy(msg,&num,sizeof(num));
       ret = write(writefd, msg, sizeof(msg) );
        if(ret <=0){
            printf("error\n");
            exit(EXIT_SUCCESS);
        }
        else{
            printf("[%d] has sent the bet\n", getpid());
            break;
        }
    }
    //sleep(1);
    msleep(30);
    int lck;
    while(1){
        
        ret = read(readfd, msg, sizeof(msg) );
        memcpy(&lck,msg, sizeof(int));
        if(ret == -1 && errno ==EAGAIN){
            ERR("read");
            continue;
        }
        else if(ret == 0){
            printf("ERR\n");
        }
        else{
            printf("[%d] received the num, %d\n", getpid(), lck);
            break;
        }
    }


    if(num == lck ){
        printf("[%d]: I won\n ", getpid());
        M+=35;
        int s_m = rand()%100;
        if(s_m<10){
            printf("[%d]: I saved [%d]", getpid(), M);
            M-=100000000000000;
            break;
        }
    }
    else{
        printf("%d I lost I have %d\n", getpid(), M);
        int s_m = rand()%100;
        if(s_m<10){
            M-=35;
            printf("[%d]: I saved [%d]", getpid(), M);
            M-=100000000000000;
        }
        else{
            M-=35;
        }
        
    }
    if(M<=0){
        printf("[%d]: I'm broke\n ", getpid());
        close(writefd);
        break;
    }
    msleep(30);
    //printf("\n");
}
    return;
}

void create_children(int N, int M){
    int ret;
    int player_pipes[N][2];
    int dealer_pipe[2];
    int pids[N];
    for(int i = 0; i<N;i++){
        if(pipe(player_pipes[i])==-1){
            ERR("pipe");
        }
    }
    if(pipe(dealer_pipe)==-1){
        ERR("pipe");
    }

    for(int i = 0; i<N; i++){
        ret =fork();
        if(ret == 0){
            for(int k=0; k<N;k++){
                if(i!=k){
                    close(player_pipes[k][0]);
                    close(player_pipes[k][1]);
                }
            }
            close(player_pipes[i][0]);
            close(dealer_pipe[1]);
            child_work(M, player_pipes[i][1], dealer_pipe[0]);
            close(player_pipes[i][1]);
            close(dealer_pipe[0]);
            exit(EXIT_SUCCESS);
        }
        if(ret==-1){
            ERR("fork()");
        }
        else{
            pids[i] = ret;
        }
    }
    for(int i =0; i<N; i++){
        close(player_pipes[i][1]);
    }
    close(dealer_pipe[0]);
    Dealer(dealer_pipe[1], player_pipes, N, pids);
    wait(NULL);
    return;
}
int main (int argc, char** argv){
    if(argc!=3){
        printf("usage");
        exit(EXIT_FAILURE);
    }
    int N,M;
    N=atoi(argv[1]);
    M=atoi(argv[2]);
    if(N<1 || M<100){
        printf("usage");
        exit(EXIT_FAILURE);
    }
    create_children(N,M);
}
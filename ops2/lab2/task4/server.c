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

#define LIFE_SPAN 10
#define MAX_NUM 10

#define ERR(source) \
    (fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), perror(source), kill(0, SIGKILL), exit(EXIT_FAILURE))
int main(int argc, char** argv){
    mq_unlink("/chat_serv");
    if(argc!=2){
        fprintf(stderr, " USAGE <server_name>\n");
        exit(1);
    }
    char queue_name[256];
    snprintf(queue_name, sizeof(queue_name), "/chat_%s", argv[1]);
    mqd_t pin;
    struct mq_attr attr = {};
    attr.mq_maxmsg = 1;
    attr.mq_msgsize = 200; 
    if((TEMP_FAILURE_RETRY( pin=mq_open(queue_name,O_RDONLY | O_NONBLOCK | O_CREAT | O_EXCL, 0600, &attr)))==(mqd_t*)-1){
        ERR("mq_open");
    }
    char message[200];

    while(1){
        ssize_t bytes_read;
        unsigned int prio;

        // Read a message from the queue
        bytes_read = mq_receive(pin, message, sizeof(message), &prio);
        if (bytes_read == -1) {
            perror("Server: mq_receive failed");
            sleep(5);
            continue;
        }
       

        // Null-terminate the received message
        message[bytes_read] = '\0';

        // Display the message with its priority
        printf("[%u] %s\n", prio, message);
        break;
    }
    mq_close(pin);
    mq_unlink(queue_name);

    return 0;
}
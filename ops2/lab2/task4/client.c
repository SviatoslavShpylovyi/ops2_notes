#include <stdio.h>
#include <stdlib.h>
#include <mqueue.h>
#include <string.h>
#include <errno.h>

#define MAX_MSG_SIZE 1024
#define QUEUE_PERMISSIONS 0660

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <server_name> <client_name>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    char server_queue_name[256];
    snprintf(server_queue_name, sizeof(server_queue_name), "/chat_%s", argv[1]);

    mqd_t server_queue;
    char connection_message[MAX_MSG_SIZE];

    // Open the server's message queue
    server_queue = mq_open(server_queue_name, O_WRONLY);
    if (server_queue == (mqd_t) -1) {
        perror("Client: mq_open failed");
        exit(EXIT_FAILURE);
    }

    // Send the connection message with priority 0
    snprintf(connection_message, sizeof(connection_message), "%s", argv[2]);

    if (mq_send(server_queue, connection_message, strlen(connection_message) + 1, 0) == -1) {
        perror("Client: mq_send failed");
        exit(EXIT_FAILURE);
    }

    printf("Client '%s' connected to server '%s'\n", argv[2], argv[1]);

    // Close the message queue
    mq_close(server_queue);

    return 0;
}

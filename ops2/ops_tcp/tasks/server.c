#include "Common.h"
#include <ctype.h>
#include <stdint.h>
volatile sig_atomic_t do_work = 1;

void sigint_handler(int sig) {
    write(STDOUT_FILENO, "SIGINT received\n", 16);
    do_work = 0; }

int sum_of_digits(const char *str) {
    int sum = 0;
    while (*str) {
        if (isdigit(*str))
            sum += *str - '0';
        str++;
    }
    return sum;
}

int main(int argc, char **argv) {
     if (sethandler(sigint_handler, SIGINT))
        ERR("Seting SIGINT:");
    if (argc != 2) {
        fprintf(stderr, "USAGE: %s port\n", argv[0]);
        return EXIT_FAILURE;
    }

    int listen_fd = bind_tcp_socket(atoi(argv[1]), 1);
    if (listen_fd < 0) ERR("bind_tcp_socket");
    int highest_sum = 0;
    while (do_work) {
        int client_fd = add_new_client(listen_fd);
        if (!do_work) break;
        if (client_fd >= 0) {
            char buffer[128] = {0};
            ssize_t bytes = read(client_fd, buffer, sizeof(buffer) - 1);
            if (bytes > 0) {
                buffer[bytes] = '\0';
                printf("Received from client: %s\n", buffer);

                // Find ':' and extract the number part
                char *colon = strchr(buffer, ':');
                if (colon && *(colon + 1)) {
                    int sum = sum_of_digits(colon + 1);
                    if(sum>highest_sum) 
                        highest_sum = sum;
                    int16_t result = (int16_t)sum;

                    // Send back to client
                    if (bulk_write(client_fd, (char *)&result, sizeof(result)) < 0) {
                        perror("bulk_write");
                    } else {
                        printf("Sent sum: %d\n", sum);
                    }
                } else {
                    printf("Invalid message format.\n");
                }
            }
            close(client_fd);
        } else {
            usleep(100000); // No client? Sleep a bit (100ms)
        }
        //  sigprocmask(SIG_UNBLOCK, &mask, NULL);
    }
    printf("closed :(\n Highest sum is %d", highest_sum);
    close(listen_fd);
    return EXIT_SUCCESS;
}


// typedef union epoll_data {
//     void        *ptr;
//     int          fd;
//     uint32_t     u32;
//     uint64_t     u64;
// } epoll_data_t;

// struct epoll_event {
//     uint32_t     events;    // Events to monitor or which occurred
//     epoll_data_t data;      // User data (e.g., file descriptor)
// // };
// Constant	Meaning
// EPOLLIN	Data is available to read
// EPOLLOUT	Socket is ready for writing
// EPOLLERR	Error condition occurred
// EPOLLET	Use edge-triggered mode
// EPOLLHUP	Hang up (socket closed)
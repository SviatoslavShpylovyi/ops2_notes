#include "common.h"
#ifndef TEMP_FAILURE_RETRY
#define TEMP_FAILURE_RETRY(expression)             \
    (__extension__({                               \
        long int __result;                         \
        do                                         \
            __result = (long int)(expression);     \
        while (__result == -1L && errno == EINTR); \
        __result;                                  \
    }))
#endif
#define MAX_CLIENTS 4
#define MAX_USERNAME_LENGTH 32
#define MAX_MESSAGE_SIZE 64

void usage(char* program_name)
{
    fprintf(stderr, "Usage: \n");

    fprintf(stderr, "\t%s", program_name);
    set_color(2, SOP_PINK);
    fprintf(stderr, " port\n");

    fprintf(stderr, "\t  port");
    reset_color(2);
    fprintf(stderr, " - the port on which the server will run\n");

    exit(EXIT_FAILURE);
}

int main(int argc, char** argv) {
    if (argc != 2)
        usage(argv[0]);

    uint16_t port = atoi(argv[1]);
    if (port < 1024 || port >= 65535)
        usage(argv[0]);

    int main_socket = bind_tcp_socket(port, MAX_CLIENTS);

    int epoll_ds = epoll_create1(0);
    if (epoll_ds < 0)
        ERR("epoll_create");

    struct epoll_event event, events[2];

    event.events = EPOLLIN;
    event.data.fd = main_socket;
    if (epoll_ctl(epoll_ds, EPOLL_CTL_ADD, main_socket, &event) == -1)
        ERR("epoll_ctl main");

    sigset_t mask, oldmask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGPIPE);
    sigprocmask(SIG_BLOCK, &mask, &oldmask);

    int connected_fd = -1;

    while (1) {
        int ready = epoll_wait(epoll_ds, events, 2, -1);
        if (ready < 0)
            ERR("epoll_wait");

        for (int i = 0; i < ready; i++) {
            if (events[i].data.fd == main_socket) {
                // New connection
                int new_client = add_new_client(main_socket);
                if (connected_fd != -1) {
                    epoll_ctl(epoll_ds, EPOLL_CTL_DEL, connected_fd, NULL);
                    close(connected_fd);
                }
                connected_fd = new_client;

                event.events = EPOLLIN | EPOLLRDHUP;
                event.data.fd = connected_fd;
                if (epoll_ctl(epoll_ds, EPOLL_CTL_ADD, connected_fd, &event) == -1)
                    ERR("epoll_ctl client");
            } else if (events[i].data.fd == connected_fd) {
                // Client message or disconnect
                if (events[i].events & EPOLLRDHUP) {
                    epoll_ctl(epoll_ds, EPOLL_CTL_DEL, connected_fd, NULL);
                    close(connected_fd);
                    connected_fd = -1;
                    continue;
                }

                char buf;
                ssize_t count = read(connected_fd, &buf, 1);
                if (count <= 0) {
                    epoll_ctl(epoll_ds, EPOLL_CTL_DEL, connected_fd, NULL);
                    close(connected_fd);
                    connected_fd = -1;
                } else {
                    printf("%c\n", buf);
                }
            }
        }
    }

    close(main_socket);
    return EXIT_SUCCESS;
}
//https://github.com/vushauv/OPS1-L4-Consultations
#include "Common.h"

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "USAGE: %s server_ip port\n", argv[0]);
        return EXIT_FAILURE;
    }

    int sock_fd = connect_tcp_socket(argv[1], argv[2]);

    char message[64];
    snprintf(message, sizeof(message), "PID:%d", getpid());

    if (bulk_write(sock_fd, message, strlen(message)) < 0)
        ERR("write");

    int16_t result;
    if (bulk_read(sock_fd, (char *)&result, sizeof(result)) < 0)
        ERR("read");

    printf("Sum of PID digits: %d\n", result);
    close(sock_fd);
    return EXIT_SUCCESS;
}

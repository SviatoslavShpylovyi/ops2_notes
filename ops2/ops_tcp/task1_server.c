#include "Common.h"

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "USAGE: %s port\n", argv[0]);
        return EXIT_FAILURE;
    }

    int listen_fd = bind_tcp_socket(atoi(argv[1]), 1);
    int client_fd = add_new_client(listen_fd);

    if (client_fd >= 0) {
        char buffer[128];
        ssize_t bytes = bulk_read(client_fd, buffer, sizeof(buffer) - 1);
        if (bytes > 0) {
            buffer[bytes] = '\0';
            printf("Received from client: %s\n", buffer);
        }
        close(client_fd);
    }

    close(listen_fd);
    return EXIT_SUCCESS;
}

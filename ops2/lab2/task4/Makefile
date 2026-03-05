CC = gcc
CFLAGS = -Wall -g
LDFLAGS = -lrt

# Targets for executable names
SERVER = server
CLIENT = client

# Source files
SERVER_SRC = server.c
CLIENT_SRC = client.c

# Object files
SERVER_OBJ = server.o
CLIENT_OBJ = client.o

# Default target: compile both server and client
all: $(SERVER) $(CLIENT)

# Rule to compile the server
$(SERVER): $(SERVER_SRC)
	$(CC) $(CFLAGS) -o $(SERVER) $(SERVER_SRC) $(LDFLAGS)

# Rule to compile the client
$(CLIENT): $(CLIENT_SRC)
	$(CC) $(CFLAGS) -o $(CLIENT) $(CLIENT_SRC) $(LDFLAGS)

# Clean up object files and executables
clean:
	rm -f $(SERVER) $(CLIENT) $(SERVER_OBJ) $(CLIENT_OBJ)

# Optional target to display the list of targets
help:
	@echo "Targets:"
	@echo "  all    - Build both server and client"
	@echo "  clean  - Remove object files and executables"
	@echo "  help   - Show this help message"

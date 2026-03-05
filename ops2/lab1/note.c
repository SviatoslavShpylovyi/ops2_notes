

fifo flags: 
O_RDONLY	Open FIFO for reading only
O_WRONLY	Open FIFO for writing only
O_RDWR	Open FIFO for both reading and writing (rarely used)
O_NONBLOCK	Open FIFO in non-blocking mode
O_CREAT	Create the FIFO if it does not exist (used with mkfifo())
O_TRUNC	Truncate the file if it exists (not typically used with FIFOs)
O_APPEND	Writes are appended to the file (not useful for FIFOs)
O_CLOEXEC	Close the file descriptor when exec() is called
O_EXCL	Prevent creation if the file already exists (used with O_CREAT)


if (mkfifo(argv[1], S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP) < 0)
        if (errno != EEXIST)
            ERR("create fifo");
    if ((fifo = open(argv[1], O_RDONLY)) < 0)
        ERR("open");
/// @brief ///////////////////////////////////////////////////////
/// @param fifo 
/// @param file //
void write_to_fifo(int fifo, int file)
        {
            int64_t count;
            char buffer[PIPE_BUF];
            char *buf;
            *((pid_t *)buffer) = getpid();
            buf = buffer + sizeof(pid_t);
        
            do
            {
                if ((count = read(file, buf, MSG_SIZE)) < 0)
                    ERR("Read:");
                if (count < MSG_SIZE)
                    memset(buf + count, 0, MSG_SIZE - count);
                if (count > 0)
                    if (write(fifo, buffer, PIPE_BUF) < 0)
                        ERR("Write:");
            } while (count == MSG_SIZE);
        }
/// @brief //////////////////////////////////////////////////////////////
/// @param fifo //


void read_from_fifo(int fifo)
        {
            ssize_t count;
            char c;
            do
            {
                if ((count = read(fifo, &c, 1)) < 0)
                    ERR("read");
                if (count > 0 && isalnum(c))
                    printf("%c", c);
            } while (count > 0);
        }



pipe()

if (TEMP_FAILURE_RETRY(read(fd, &c, 1)) < 1)
            ERR("read");

            https://github.com/michau-s/OPS2-L1-Consultations

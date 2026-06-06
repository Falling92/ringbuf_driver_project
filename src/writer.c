#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

int main()
{
    int fd;
    char msg[256];

    printf("Please input message: ");
    fgets(msg, sizeof(msg), stdin);

    msg[strcspn(msg, "\n")] = '\0';

    fd = open("/dev/ringbuf_dev", O_WRONLY);
    if (fd < 0) {
        perror("open");
        return 1;
    }

    write(fd, msg, strlen(msg));
    printf("Writer wrote: %s\n", msg);

    close(fd);
    return 0;
}
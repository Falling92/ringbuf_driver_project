#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

int main()
{
    int fd;
    char buf[256];
    int n;

    memset(buf, 0, sizeof(buf));

    fd = open("/dev/ringbuf_dev", O_RDONLY);
    if (fd < 0) {
        perror("open");
        return 1;
    }

    printf("Reader is waiting for data...\n");

    n = read(fd, buf, sizeof(buf) - 1);
    if (n < 0) {
        perror("read");
        close(fd);
        return 1;
    }

    buf[n] = '\0';
    printf("Reader read: %s\n", buf);

    close(fd);
    return 0;
}

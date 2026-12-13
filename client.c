#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>

#define PORT 5000

int main(void)
{
    int sock, rf, n, len, fd_out = -1;
    long remaining = 0;
    struct sockaddr_in addr = {0};
    struct pollfd fds[2];
    char buf[256];

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) { perror("socket"); return 1; }
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) == -1) { perror("connect"); return 1; }

    fds[0].fd = 0;    fds[0].events = POLLIN;
    fds[1].fd = sock; fds[1].events = POLLIN;

    while (1) {
        if (poll(fds, 2, -1) == -1) { perror("poll"); break; }

        if (fds[0].revents & POLLIN) {
            n = read(0, buf, sizeof(buf) - 1);
            if (n <= 0) break;
            buf[n] = 0;
            if (strncmp(buf, "/send ", 6) == 0) {
                char name[64], hdr[128];
                struct stat st;
                buf[strcspn(buf, "\n")] = 0;
                strncpy(name, buf + 6, sizeof(name) - 1);
                name[sizeof(name) - 1] = 0;
                if (stat(name, &st) == -1) { perror("stat"); continue; }
                rf = open(name, O_RDONLY);
                if (rf == -1) { perror("open"); continue; }
                len = snprintf(hdr, sizeof(hdr), "FILE %s %ld\n", name, (long)st.st_size);
                write(sock, hdr, len);
                while ((n = read(rf, buf, sizeof(buf))) > 0)
                    write(sock, buf, n);
                close(rf);
            } else {
                write(sock, buf, n);
            }
        }

        if (fds[1].revents & POLLIN) {
            n = read(sock, buf, sizeof(buf) - 1);
            if (n <= 0) { printf("server closed\n"); break; }
            buf[n] = 0;

            if (remaining > 0) {
                write(fd_out, buf, n);
                remaining -= n;
                if (remaining <= 0) close(fd_out);
            } else if (strncmp(buf, "FILE ", 5) == 0) {
                char name[64], out[80];
                long size = 0;
                char *nl = strchr(buf, '\n');
                sscanf(buf, "FILE %63s %ld", name, &size);
                if (strchr(name, '/') != NULL || nl == NULL) {
                    printf("refused file name\n");
                } else {
                    int left = n - (nl - buf + 1);
                    snprintf(out, sizeof(out), "recv_%s", name);
                    fd_out = open(out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    if (left > 0) write(fd_out, nl + 1, left);
                    remaining = size - left;
                    if (remaining <= 0) close(fd_out);
                    printf("received file: %s\n", out);
                }
            } else {
                write(1, buf, n);
            }
        }
    }
    close(sock);
    return 0;
}

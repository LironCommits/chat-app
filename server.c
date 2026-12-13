#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 5000
#define MAX_FDS 10

int main(void)
{
    int srv, cli, rf, nfds = 1, i, j, n, one = 1, hist;
    long remaining = 0;
    struct sockaddr_in addr = {0};
    struct pollfd fds[MAX_FDS];
    char buf[256];

    srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv == -1) { perror("socket"); return 1; }
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);
    if (bind(srv, (struct sockaddr *)&addr, sizeof(addr)) == -1) { perror("bind"); return 1; }
    if (listen(srv, 5) == -1) { perror("listen"); return 1; }
    hist = open("history.txt", O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (hist == -1) { perror("open"); return 1; }

    fds[0].fd = srv;
    fds[0].events = POLLIN;

    while (1) {
        if (poll(fds, nfds, -1) == -1) { perror("poll"); break; }

        if (fds[0].revents & POLLIN) {
            cli = accept(srv, NULL, NULL);
            if (cli == -1) {
                perror("accept");
            } else if (nfds == MAX_FDS) {
                close(cli);
            } else {
                rf = open("history.txt", O_RDONLY);
                if (rf >= 0) {
                    while ((n = read(rf, buf, sizeof(buf))) > 0)
                        write(cli, buf, n);
                    close(rf);
                }
                fds[nfds].fd = cli;
                fds[nfds].events = POLLIN;
                fds[nfds].revents = 0;
                nfds++;
            }
        }

        for (i = 1; i < nfds; i++) {
            if (!(fds[i].revents & POLLIN)) continue;
            n = read(fds[i].fd, buf, sizeof(buf) - 1);
            if (n <= 0) {
                close(fds[i].fd);
                fds[i] = fds[nfds - 1];
                nfds--;
                i--;
                continue;
            }
            buf[n] = 0;

            if (remaining > 0) {
                remaining -= n;
            } else if (strncmp(buf, "FILE ", 5) == 0) {
                char name[64];
                long size = 0;
                char *nl = strchr(buf, '\n');
                sscanf(buf, "FILE %63s %ld", name, &size);
                remaining = size;
                if (nl != NULL) remaining -= n - (nl - buf + 1);
            } else {
                write(hist, buf, n);
            }

            for (j = 1; j < nfds; j++) {
                if (j == i) continue;
                write(fds[j].fd, buf, n);
            }
        }
    }
    return 0;
}

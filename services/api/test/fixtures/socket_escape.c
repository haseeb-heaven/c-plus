#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char **argv) {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    printf("inet_socket=%s\n", s < 0 ? "denied" : "opened");
    if (s >= 0) {
        struct sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_port = htons((unsigned short)(argc > 1 ? atoi(argv[1]) : 80));
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        int rc = connect(s, (struct sockaddr *)&addr, sizeof(addr));
        printf("connect=%s\n", rc < 0 ? "denied" : "opened");
        close(s);
    }
    int u = socket(AF_UNIX, SOCK_STREAM, 0);
    printf("unix_socket=%s\n", u < 0 ? "denied" : "opened");
    if (u >= 0) close(u);
    int pair[2] = {-1, -1};
    int sp = socketpair(AF_UNIX, SOCK_STREAM, 0, pair);
    printf("socketpair=%s\n", sp < 0 ? "denied" : "opened");
    if (sp == 0) {
        close(pair[0]);
        close(pair[1]);
    }
    return 0;
}

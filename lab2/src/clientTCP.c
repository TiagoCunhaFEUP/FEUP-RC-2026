/**      (C)2000-2021 FEUP
 *       tidy up some includes and parameters
 * */

#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <unistd.h>

#include <string.h>

#define SERVER_PORT 21
#define SERVER_ADDR "193.137.29.15"
#define TRUE 1
#define FALSE 0

char server_rsp[1024];

int main(int argc, char **argv) {

    if (argc > 1)
        printf("**** No arguments needed. They will be ignored. Carrying ON.\n");
    int sockfd;
    struct sockaddr_in server_addr;
    char buf[256];
    // size_t bytes;

    /*server address handling*/
    bzero((char *) &server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(SERVER_ADDR);    /*32 bit Internet address network byte ordered*/
    server_addr.sin_port = htons(SERVER_PORT);        /*server TCP port must be network byte ordered */

    /*open a TCP socket*/
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket()");
        exit(-1);
    }
    /*connect to the server*/
    if (connect(sockfd,
                (struct sockaddr *) &server_addr,
                sizeof(server_addr)) < 0) {
        perror("connect()");
        exit(-1);
    }

    ssize_t response = read(sockfd, server_rsp ,sizeof(server_rsp)-1);

        if (response <= 0) {
            perror("read()");
            exit(-1);
        }
        server_rsp[response] = '\0';
        printf("%s", server_rsp);

    while (TRUE) {
        printf("Write a command: ");

        fgets(buf, sizeof(buf), stdin);
        buf[strcspn(buf, "\n")] = '\0';
        strcat(buf, "\r\n");

        write(sockfd, buf, strlen(buf));



        response = read(sockfd, server_rsp ,sizeof(server_rsp)-1);

        if (response <= 0) {
            perror("read()");
            exit(-1);
        }
        server_rsp[response] = '\0';
        printf("%s", server_rsp);

        if (!strcmp(buf, "QUIT\r\n")) {
            printf("Leaving...\n");
            break;
        }
    }
    /*send a string to the server
    bytes = write(sockfd, buf, strlen(buf));
    if (bytes > 0)
        printf("Bytes escritos %ld\n", bytes);
    else {
        perror("write()");
        exit(-1);
    } */

    if (close(sockfd)<0) {
        perror("close()");
        exit(-1);
    }
    return 0;
}

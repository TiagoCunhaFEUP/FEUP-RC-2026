#include "parse_url.h"
#include "getip.h"
#include "parse_pasv.h"

#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <unistd.h>

#include <string.h>

#define SERVER_PORT 21
#define TRUE 1
#define FALSE 0

char server_rsp[1024];

int connect_to(const char *ip, int port) {
    
    struct sockaddr_in server_addr;
    int fd;

    /*server address handling*/
    bzero((char *) &server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(ip);    /*32 bit Internet address network byte ordered*/
    server_addr.sin_port = htons(port);        /*server TCP port must be network byte ordered */

    /*open a TCP socket*/
    if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket()");
        return -1;
    }
    /*connect to the server*/
    if (connect(fd,
                (struct sockaddr *) &server_addr,
                sizeof(server_addr)) < 0) {
        perror("connect()");
        return -1;
    }
    return fd;
}

int main(int argc, char **argv) {

    if (argc != 2) {
        printf("Usage: %s ftp://[user:pass@]host/path\n", argv[0]);
        return -1;
    }
    if (strcmp(argv[0], "./download")) {
        printf("First argument must be: \"./download\"\n");
        return 0;
    }

    
    char buf[256];
    struct url u;
    char ip_data[64];
    int port_data;
    int sockfd = -1; // control 
    int datafd = -1; // data
    /*URL parsing*/

    if (parse_url(argv[1], &u)) {
        printf("Invalid URL.\n");
        return 0;
    }

    char ip[64];

    /*get server ip address*/

    if (get_ip(u.host, ip)) {
        printf("IP address could not be __.\n");
        return -1;
    }
    
    sockfd = connect_to(ip, SERVER_PORT);
    if (sockfd < 0) { 
        printf("Erro: Connection to server cannot be established.\n");
        close(sockfd);
        return -1;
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

        if (!strncmp(server_rsp, "227", 3)) {
            
            
            if (!parse_pasv(server_rsp, ip_data, &port_data)) {
                printf("-> Data in %s:%d\n", ip_data, port_data);
            }

            // open data connection

            datafd = connect_to(ip_data, port_data);
            if (datafd < 0) { 
                printf("Error: Connection to server cannot be established.\n");
                close(sockfd);
                return -1;
            }
        }

        // receive code 150 
        if (!strncmp(server_rsp, "150", 3) || !strncmp(server_rsp, "125", 3)) {
            // create and download file
            FILE *fptr = fopen("output.txt", "w");

            if (fptr == NULL) {
                perror("fopen()");
                close(datafd);
                close(sockfd);
                return -1;
            }

            // read buf with info
            ssize_t bytes_read; 
            char file_buffer[1024];
            int failed = FALSE;

            while((bytes_read = read(datafd, file_buffer ,sizeof(file_buffer))) > 0) {
                
                if (fwrite(file_buffer, 1, bytes_read, fptr) < (size_t) bytes_read) {
                    perror("fwrite()");
                    failed = TRUE;
                    break;
                }
                if (bytes_read < 0) {
                    printf("read(): Data could not be correctly read from the data connection.\n ");
                    failed = TRUE; 
                }

                if (fclose(fptr) == EOF) {
                    perror("fclose()");
                    failed = TRUE;
                }
                
                close(datafd);
                datafd = -1;

                if (failed) {
                    printf("Error: file transfer failed.\n");
                    remove("output.txt");
                    close(sockfd);
                    return -1;
                }

                response = read(sockfd, server_rsp, sizeof(server_rsp) - 1);
                if (response <= 0) {
                    perror("read()");
                    close(sockfd);
                    return -1;
                }

                server_rsp[response]= '\0';
                printf("%s", server_rsp);

                if (strncmp(server_rsp, "226", 3)) {
                    printf("Error: server did not confirm the transfer (expected 226).\n");
                    close(sockfd);
                    return -1;
                }
                printf("Transfer complete.\n");
            }
            
            
        }
        
        // Transfer complete 
        if (!strncmp(server_rsp, "226", 3)) {
            printf("File transfer complete.\n");
            printf("Closing data connection...\n");
            close(datafd);
        }
        if (!strcmp(buf, "QUIT\r\n")) {
            printf("Leaving...\n");
            break;
        }
    }

    if (close(sockfd)<0) {
        perror("close()");
        exit(-1);
    }
    return 0;
}

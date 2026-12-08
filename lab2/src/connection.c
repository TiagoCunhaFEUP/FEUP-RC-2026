#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#include "connection.h"

#include <stdbool.h>

int connect_to_server(struct in_addr ip)
{
    int sockfd;
    struct sockaddr_in server_addr;

    // Initialize server address
    bzero((char*)&server_addr, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr = ip;
    server_addr.sin_port = htons(FTP_PORT);

    // Create TCP socket
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        perror("socket()");
        return -1;
    }

    // Establish TCP connection
    if (connect(sockfd, (struct sockaddr*)&server_addr,
                sizeof(server_addr)) < 0)
    {
        perror("connect()");
        if (close(sockfd) < 0)
        {
            perror("close()");
            return -1;
        }
        return -1;
    }

    return sockfd;
}

int read_response(int sockfd, char* response, size_t size)
{
    size_t total = 0;
    char line[1024];
    int code;
    bool first_line = true;

    while (1)
    {
        size_t line_length = 0;
        char c;

        while (line_length < sizeof(line) - 1)
        {
            ssize_t bytes = read(sockfd, &c, 1);

            if (bytes < 0)
            {
                perror("read()");
                return -1;
            }

            if (bytes == 0)
            {
                fprintf(stderr, "Error: Server closed the connection\n");
                return -1;
            }

            line[line_length++] = c;

            if (c == '\n')
                break;
        }

        line[line_length] = '\0';

        if (total + line_length >= size)
        {
            fprintf(stderr, "Error: FTP response too long\n");
            return -1;
        }

        memcpy(response + total, line, line_length);
        total += line_length;
        response[total] = '\0';

        if (first_line)
        {
            if (sscanf(line, "%d", &code) != 1)
            {
                fprintf(stderr, "Error: Invalid FTP response\n");
                return -1;
            }

            // Check whether this is a multiline response
            if (line[3] != '-')
            {
                break;
            }

            first_line = false;
        }
        else
        {
            // End of multiline response (same code followed by a space)
            if (strncmp(line, response, 3) == 0 && line[3] == ' ')
            {
                break;
            }
        }
    }

    return 0;
}

int send_command(int sockfd, const char* command)
{
    char buffer[1024];
    int length;
    int total = 0;
    int bytes;

    length = snprintf(buffer, sizeof(buffer), "%s\r\n", command);

    if (length < 0)
    {
        fprintf(stderr, "Error formatting FTP command\n");
        return -1;
    }

    if ((size_t)length >= sizeof(buffer))
    {
        fprintf(stderr, "Error: FTP command too long\n");
        return -1;
    }

    while (total < length)
    {
        bytes = write(sockfd, buffer + total, length - total);

        if (bytes < 0)
        {
            perror("write()");
            return -1;
        }

        if (bytes == 0)
        {
            fprintf(stderr, "Error: Connection closed while sending command\n");
            return -1;
        }

        total += bytes;
    }

    return 0;
}

int parse_pasv_response(const char* response, struct in_addr* ip, int* port)
{
    int h1, h2, h3, h4;
    int p1, p2;
    const char* start;
    char closing;

    if (response == NULL || ip == NULL || port == NULL)
    {
        fprintf(stderr, "Error: Invalid function arguments\n");
        return -1;
    }

    if (strncmp(response, "227", 3) != 0)
    {
        fprintf(stderr, "Error: Invalid passive mode response\n");
        return -1;
    }

    start = strchr(response, '(');

    if (start == NULL)
    {
        fprintf(stderr, "Error: Invalid passive mode response format\n");
        return -1;
    }

    if (sscanf(start + 1, "%d,%d,%d,%d,%d,%d%c",
               &h1, &h2, &h3, &h4, &p1, &p2, &closing) != 7
        || closing != ')')
    {
        fprintf(stderr, "Error: Could not parse passive mode response\n");
        return -1;
    }

    if (h1 < 0 || h1 > 255 || h2 < 0 || h2 > 255 ||
        h3 < 0 || h3 > 255 || h4 < 0 || h4 > 255 ||
        p1 < 0 || p1 > 255 || p2 < 0 || p2 > 255)
    {
        fprintf(stderr, "Error: Invalid IP address or port in response\n");
        return -1;
    }

    unsigned char address[4] = {h1, h2, h3, h4};

    memcpy(&ip->s_addr, address, sizeof(address));

    *port = p1 * 256 + p2;

    return 0;
}

int connect_to_data_server(struct in_addr ip, int port)
{
    int sockfd;
    struct sockaddr_in server_addr;

    bzero((char*)&server_addr, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr = ip;
    server_addr.sin_port = htons(port);

    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        perror("socket()");
        return -1;
    }

    if (connect(sockfd, (struct sockaddr*)&server_addr,
                sizeof(server_addr)) < 0)
    {
        perror("connect()");
        if (close(sockfd) < 0)
        {
            perror("close()");
            return -1;
        }
        return -1;
    }

    return sockfd;
}

int download_file(int data_sockfd, const char* filename)
{
    FILE* file;
    char buffer[4096];
    ssize_t bytes;

    file = fopen(filename, "wb");

    if (file == NULL)
    {
        perror("fopen()");
        return -1;
    }

    while ((bytes = read(data_sockfd, buffer, sizeof(buffer))) > 0)
    {
        if (fwrite(buffer, 1, bytes, file) != (size_t)bytes)
        {
            perror("fwrite()");
            fclose(file);
            return -1;
        }
    }

    if (bytes < 0)
    {
        perror("read()");
        fclose(file);
        return -1;
    }

    if (fclose(file) != 0)
    {
        perror("fclose()");
        return -1;
    }

    return 0;
}

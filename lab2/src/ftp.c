#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "ftp.h"
#include "connection.h"

#define RESPONSE_SIZE 1024
#define COMMAND_SIZE 1024

int ftp_login(int control_sockfd, const char* username, const char* password)
{
    char response[RESPONSE_SIZE];
    char command[COMMAND_SIZE];
    int length;

    // Read FTP welcome response
    if (read_response(control_sockfd, response, sizeof(response)) != 0)
        return -1;

    printf("Server response: %s", response);

    if (strncmp(response, "220", 3) != 0)
    {
        fprintf(stderr, "Error: FTP server not ready\n");
        return -1;
    }

    // Send username
    length = snprintf(command, sizeof(command), "USER %s", username);

    if (length < 0 || (size_t)length >= sizeof(command))
    {
        fprintf(stderr, "Error: FTP username command too long\n");
        return -1;
    }

    if (send_command(control_sockfd, command) != 0)
        return -1;

    // Read username response
    if (read_response(control_sockfd, response, sizeof(response)) != 0)
        return -1;

    printf("USER response: %s", response);

    // Check whether password is required
    if (strncmp(response, "331", 3) == 0)
    {
        // Send password
        length = snprintf(command, sizeof(command), "PASS %s", password);

        if (length < 0 || (size_t)length >= sizeof(command))
        {
            fprintf(stderr, "Error: FTP password command too long\n");
            return -1;
        }

        if (send_command(control_sockfd, command) != 0)
            return -1;

        // Read password response
        if (read_response(control_sockfd, response, sizeof(response)) != 0)
            return -1;

        printf("PASS response: %s", response);
    }

    // Check authentication result
    if (strncmp(response, "230", 3) != 0)
    {
        fprintf(stderr, "Error: FTP authentication failed\n");
        return -1;
    }

    printf("FTP authentication successful!\n");

    return 0;
}

int ftp_set_binary_mode(int control_sockfd)
{
    char response[RESPONSE_SIZE];

    // Send TYPE I command
    if (send_command(control_sockfd, "TYPE I") != 0)
        return -1;

    // Read server response
    if (read_response(control_sockfd, response, sizeof(response)) != 0)
        return -1;

    printf("TYPE response: %s", response);

    if (strncmp(response, "200", 3) != 0)
    {
        fprintf(stderr, "Error: Could not set binary transfer mode\n");
        return -1;
    }

    return 0;
}

int ftp_open_data_connection(int control_sockfd)
{
    char response[RESPONSE_SIZE];
    struct in_addr passive_ip;
    int passive_port;
    int data_sockfd;

    // Request passive mode
    if (send_command(control_sockfd, "PASV") != 0)
        return -1;

    // Read server response
    if (read_response(control_sockfd, response, sizeof(response)) != 0)
        return -1;

    printf("PASV response: %s", response);

    if (strncmp(response, "227", 3) != 0)
    {
        fprintf(stderr, "Error: Could not enter passive mode\n");
        return -1;
    }

    // Parse passive address and port
    if (parse_pasv_response(response, &passive_ip, &passive_port) != 0)
        return -1;

    printf("Passive IP: %s\n", inet_ntoa(passive_ip));
    printf("Passive port: %d\n", passive_port);

    // Establish data connection
    data_sockfd = connect_to_data_server(passive_ip, passive_port);

    if (data_sockfd < 0)
    {
        fprintf(stderr, "Error: Could not establish data connection\n");
        return -1;
    }

    printf("Data connection established!\n");

    return data_sockfd;
}

int ftp_retrieve_file(int control_sockfd, int data_sockfd,
                      const char* remote_path, const char* local_filename)
{
    char response[RESPONSE_SIZE];
    char command[COMMAND_SIZE];
    int length;

    // Prepare RETR command
    length = snprintf(command, sizeof(command), "RETR %s", remote_path);

    if (length < 0 || (size_t)length >= sizeof(command))
    {
        fprintf(stderr, "Error: FTP command too long\n");
        close(data_sockfd);
        return -1;
    }

    // Send RETR through the control connection
    if (send_command(control_sockfd, command) != 0)
    {
        close(data_sockfd);
        return -1;
    }

    if (read_response(control_sockfd, response, sizeof(response)) != 0)
    {
        close(data_sockfd);
        return -1;
    }

    printf("RETR response: %s", response);

    if (strncmp(response, "150", 3) != 0 &&
        strncmp(response, "125", 3) != 0)
    {
        fprintf(stderr, "Error: Server could not start file transfer\n");
        close(data_sockfd);
        return -1;
    }

    // Download file through the data connection
    printf("Downloading %s...\n", local_filename);

    if (download_file(data_sockfd, local_filename) != 0)
    {
        close(data_sockfd);
        return -1;
    }

    printf("Download completed!\n");

    close(data_sockfd);

    // Read final transfer response through the control connection
    if (read_response(control_sockfd, response, sizeof(response)) != 0)
        return -1;

    printf("Transfer response: %s", response);

    if (strncmp(response, "226", 3) != 0 &&
        strncmp(response, "250", 3) != 0)
    {
        fprintf(stderr, "Error: File transfer was not completed successfully\n");
        return -1;
    }

    return 0;
}

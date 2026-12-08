#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>

#include "parser.h"
#include "resolver.h"
#include "connection.h"
#include "ftp.h"

/**
 * @brief Main entry point of the FTP client.
 *
 * Parses the FTP URL, resolves the server hostname, establishes
 * the FTP control connection, authenticates with the server,
 * and downloads the requested file through a passive-mode
 * data connection.
 *
 * @param argc Number of command-line arguments.
 * @param argv Command-line arguments. Expects an FTP URL as argv[1].
 * @return 0 on success, -1 if an error occurs.
 */
int main(int argc, char* argv[])
{
    FTP_URL ftp = {0};
    struct in_addr ip;
    int sockfd;
    int data_sockfd;
    const char* filename;
    char download_path[1024];

    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <ftp-url>\n", argv[0]);
        return -1;
    }

    // Parse FTP URL
    if (parse_url(argv[1], &ftp) != 0)
        return -1;

    printf("URL successfully parsed!\n");

    // Create downloads directory if it does not already exist
    if (mkdir("../downloads", 0755) != 0 && errno != EEXIST)
    {
        perror("mkdir()");
        return -1;
    }

    // Extract filename from FTP path
    filename = strrchr(ftp.path, '/') + 1;

    // Build local download path
    snprintf(download_path, sizeof(download_path), "../downloads/%s", filename);

    // Set anonymous credentials if none were provided
    if (ftp.username[0] == '\0')
    {
        strcpy(ftp.username, "anonymous");
        strcpy(ftp.password, "anonymous");
    }

    // Resolve FTP server hostname
    if (resolve_host(ftp.host, &ip) != 0)
        return -1;

    printf("IP Address: %s\n", inet_ntoa(ip));

    // Establish control connection
    sockfd = connect_to_server(ip);

    if (sockfd < 0)
    {
        fprintf(stderr, "Error: Could not establish FTP connection\n");
        return -1;
    }

    printf("Connected to FTP server!\n");

    // Authenticate with FTP server
    if (ftp_login(sockfd, ftp.username, ftp.password) != 0)
    {
        close(sockfd);
        return -1;
    }

    // Set binary transfer mode
    if (ftp_set_binary_mode(sockfd) != 0)
    {
        close(sockfd);
        return -1;
    }

    // Establish passive-mode data connection
    data_sockfd = ftp_open_data_connection(sockfd);

    if (data_sockfd < 0)
    {
        close(sockfd);
        return -1;
    }

    // Retrieve and download requested file
    if (ftp_retrieve_file(sockfd, data_sockfd, ftp.path, download_path) != 0)
    {
        close(sockfd);
        return -1;
    }

    // Close control connection
    close(sockfd);

    return 0;
}

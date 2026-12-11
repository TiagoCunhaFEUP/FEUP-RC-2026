#ifndef CONNECTION_H
#define CONNECTION_H

#include <netinet/in.h>

#define FTP_PORT 21

/**
 * @brief Establishes a TCP connection to an FTP server.
 *
 * Connects to the server using its IPv4 address and the FTP control port (21).
 *
 * @param ip IPv4 address of the FTP server.
 * @return Socket descriptor on success, -1 on failure.
 */
int connect_to_server(struct in_addr ip);

/**
 * @brief Reads an FTP response from the server.
 *
 * Reads the response from the control connection, supporting both
 * single-line and multiline FTP responses.
 *
 * @param sockfd Socket connected to the FTP control server.
 * @param response Buffer where the received response is stored.
 * @param size Maximum size of the response buffer.
 * @return 0 on success, -1 on failure.
 */
int read_response(int sockfd, char* response, size_t size);

/**
 * @brief Sends an FTP command to the server.
 *
 * Appends the required CRLF characters and sends the command
 * through the control connection.
 *
 * @param sockfd Socket connected to the FTP control server.
 * @param command FTP command to send.
 * @return 0 on success, -1 on failure.
 */
int send_command(int sockfd, const char* command);

/**
 * @brief Parses an FTP passive-mode response.
 *
 * Extracts the server's IPv4 address and port from a 227 PASV response.
 *
 * @param response FTP server response containing the passive-mode address.
 * @param ip Structure where the extracted IPv4 address is stored.
 * @param port Variable where the extracted port is stored.
 * @return 0 on success, -1 on failure.
 */
int parse_pasv_response(const char* response, struct in_addr* ip, int* port);

/**
 * @brief Establishes a TCP data connection in passive mode.
 *
 * Connects to the IP address and port provided by the FTP server
 * in its PASV response.
 *
 * @param ip IPv4 address of the FTP data server.
 * @param port Port of the FTP data server.
 * @return Socket descriptor on success, -1 on failure.
 */
int connect_to_data_server(struct in_addr ip, int port);

/**
 * @brief Downloads a file through an FTP data connection.
 *
 * Receives data from the data socket and saves it to a local file
 * using the specified filename.
 *
 * @param data_sockfd Socket connected to the FTP data server.
 * @param filename Name of the local file where the data is saved.
 * @return 0 on success, -1 on failure.
 */
int download_file(int data_sockfd, const char* filename);

#endif

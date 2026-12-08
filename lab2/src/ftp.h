#ifndef FTP_H
#define FTP_H

/**
 * @brief Authenticates with the FTP server.
 *
 * Reads the server's welcome response, sends the USER command
 * and, if required, sends the PASS command.
 *
 * @param control_sockfd Socket connected to the FTP control server.
 * @param username FTP username.
 * @param password FTP password.
 * @return 0 on success, -1 on failure.
 */
int ftp_login(int control_sockfd, const char* username, const char* password);

/**
 * @brief Sets the FTP transfer mode to binary.
 *
 * Sends the TYPE I command and checks the server response.
 *
 * @param control_sockfd Socket connected to the FTP control server.
 * @return 0 on success, -1 on failure.
 */
int ftp_set_binary_mode(int control_sockfd);

/**
 * @brief Establishes a passive-mode data connection.
 *
 * Sends the PASV command, parses the server response and
 * establishes a TCP connection to the returned address and port.
 *
 * @param control_sockfd Socket connected to the FTP control server.
 * @return Data socket descriptor on success, -1 on failure.
 */
int ftp_open_data_connection(int control_sockfd);

/**
 * @brief Retrieves a file from the FTP server.
 *
 * Sends the RETR command, downloads the file and checks the
 * final server response. This function closes the data socket.
 *
 * @param control_sockfd Socket connected to the FTP control server.
 * @param data_sockfd Socket connected to the FTP data server.
 * @param remote_path Path of the file on the FTP server.
 * @param local_filename Name used to save the downloaded file.
 * @return 0 on success, -1 on failure.
 */
int ftp_retrieve_file(int control_sockfd, int data_sockfd,
                      const char* remote_path, const char* local_filename);

#endif

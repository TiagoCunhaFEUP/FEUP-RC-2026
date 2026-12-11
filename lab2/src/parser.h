#ifndef PARSER_H
#define PARSER_H

#define MAX_HOST_LENGTH 256
#define MAX_USER_LENGTH 128
#define MAX_PASSWORD_LENGTH 128
#define MAX_PATH_LENGTH 512

/**
 * @brief Structure containing the components of an FTP URL.
 */
typedef struct
{
    char username[MAX_USER_LENGTH];
    char password[MAX_PASSWORD_LENGTH];
    char host[MAX_HOST_LENGTH];
    char path[MAX_PATH_LENGTH];
} FTP_URL;

/**
 * @brief Parses an FTP URL into its components.
 *
 * Extracts the username, password, hostname and file path
 * from an FTP URL. If credentials are omitted, the username
 * and password fields remain empty.
 *
 * @param url FTP URL to parse.
 * @param ftp Structure where the parsed components are stored.
 * @return 0 on success, -1 on failure.
 */
int parse_url(const char* url, FTP_URL* ftp);

#endif

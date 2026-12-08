#include <stdio.h>
#include <string.h>
#include "parser.h"

int parse_url(const char* url, FTP_URL* ftp)
{
    const char* current_position;
    const char* at_sign;
    const char* slash;
    const char* colon;
    size_t length;

    if (url == NULL || ftp == NULL)
    {
        fprintf(stderr, "Error: Invalid function arguments\n");
        return -1;
    }

    // Reject whitespace and ASCII control characters in the URL
    for (size_t i = 0; url[i] != '\0'; i++)
    {
        unsigned char c = (unsigned char)url[i];

        if (c <= 32 || c == 127)
        {
            fprintf(stderr, "Error: URL contains invalid characters\n");
            return -1;
        }
    }

    if (strncmp(url, "ftp://", 6) != 0)
    {
        fprintf(stderr, "Error: URL must start with ftp://\n");
        return -1;
    }

    current_position = url + 6; // Skip the "ftp://" prefix
    at_sign = strchr(current_position, '@'); // Get the position of the first '@' character
    slash = strchr(current_position, '/'); // Get the position of the first '/' character

    if (at_sign != NULL && (slash == NULL || at_sign < slash))
    {
        colon = strchr(current_position, ':');

        if (colon == NULL || colon > at_sign)
        {
            fprintf(stderr, "Error: Invalid credentials in URL\n");
            return -1;
        }

        length = colon - current_position;

        if (length == 0 || length >= MAX_USER_LENGTH)
        {
            fprintf(stderr, "Error: Invalid username\n");
            return -1;
        }

        memcpy(ftp->username, current_position, length);
        ftp->username[length] = '\0';

        current_position = colon + 1;

        length = at_sign - current_position;

        if (length == 0 || length >= MAX_PASSWORD_LENGTH)
        {
            fprintf(stderr, "Error: Invalid password\n");
            return -1;
        }

        memcpy(ftp->password, current_position, length);
        ftp->password[length] = '\0';

        current_position = at_sign + 1;
    }

    slash = strchr(current_position, '/');

    if (slash == NULL || slash == current_position)
    {
        fprintf(stderr, "Error: Missing host or file path\n");
        return -1;
    }

    length = slash - current_position;

    if (length >= MAX_HOST_LENGTH)
    {
        fprintf(stderr, "Error: Host name too long\n");
        return -1;
    }

    memcpy(ftp->host, current_position, length);
    ftp->host[length] = '\0';

    length = strlen(slash);

    if (length == 1 || length >= MAX_PATH_LENGTH)
    {
        fprintf(stderr, "Error: Invalid path\n");
        return -1;
    }

    if (slash[length - 1] == '/')
    {
        fprintf(stderr, "Error: URL must identify a file\n");
        return -1;
    }

    memcpy(ftp->path, slash, length + 1);

    return 0;
}

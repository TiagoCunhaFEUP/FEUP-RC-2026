#include <stdio.h>
#include <string.h>
#include <netdb.h>
#include "resolver.h"

int resolve_host(const char* hostname, struct in_addr* ip)
{
    struct hostent* host;

    if (hostname == NULL || ip == NULL) {
        fprintf(stderr, "Error: Invalid function arguments\n");
        return -1;
    }

    host = gethostbyname(hostname);

    if (host == NULL)
    {
        herror("gethostbyname()");
        return -1;
    }

    memcpy(ip, host->h_addr_list[0], sizeof(struct in_addr));

    return 0;
}

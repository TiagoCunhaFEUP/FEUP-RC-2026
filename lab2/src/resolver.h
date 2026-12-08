#ifndef RESOLVER_H
#define RESOLVER_H

#include <netinet/in.h>

/**
 * @brief Resolves a hostname into an IPv4 address.
 *
 * Uses gethostbyname() to obtain the IP address associated
 * with the given hostname.
 *
 * @param hostname Hostname to resolve.
 * @param ip Structure where the resolved IP address is stored.
 * @return 0 on success, -1 if the arguments are invalid or the hostname cannot be resolved.
 */
int resolve_host(const char* hostname, struct in_addr* ip);

#endif

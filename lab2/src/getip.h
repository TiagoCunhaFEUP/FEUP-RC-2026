#ifndef GETIP_H
#define GETIP_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>

int get_ip(const char *host, char *ip);

#endif 
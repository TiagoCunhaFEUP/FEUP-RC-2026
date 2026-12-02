#ifndef PARSE_PASV_H
#define PARSE_PASV_H
#include <string.h>

int parse_pasv(const char *response, char *ip, int *port);
#endif
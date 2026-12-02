#ifndef PARSE_URL_H
#define PARSE_URL_H

#include <stdio.h>
#include <string.h>

struct url {
    char user[256];
    char pass[256];
    char host[256];
    char path[256];
};

int parse_url(const char *input, struct url *u);

#endif 
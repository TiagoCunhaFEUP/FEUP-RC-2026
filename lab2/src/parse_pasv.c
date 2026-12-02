#include "parse_pasv.h"

int parse_pasv(const char *response, char *ip, int *port) {
    
    
    const char *ip_start = strchr(response, '(');
    const char *port_end = strchr(response, ')');

    if (ip_start == NULL || port_end == NULL || port_end < ip_start) return -1;


    // part of the response that matters
    // int len = port_end - ip_start - 1;
    

    int commas = 0;
    ip_start += 1;
    int j = 0;
    int p1 = 0;
    int p2 = 0;

    while (ip_start != port_end) {

        char c = *ip_start;

        /* count commas to know which part we're in */
        if (c == ',') {
            ++commas;
            if (commas < 4) ip[j++] = '.';
        } 

        else if (commas < 4) ip[j++] = c;
        else if (commas == 4) p1 = p1 * 10 + (c - '0');
        else p2 = p2 * 10 + (c - '0');
        
        ip_start++;
    }
    ip[j] = '\0';

    if (commas != 5) {
        return -1;
    }

    *port = 256 * p1 + p2;
    return 0;
}

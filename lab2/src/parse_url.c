#include <stdio.h>
#include <string.h>

struct url {
    char user[256];
    char pass[256];
    char host[256];
    char path[256];
};

int parse_url(const char *input, struct url *u) {
    
    const char *rest = input;

    // ftp://
    if (strncmp(rest, "ftp://", 6) != 0) return -1;
    
    
    rest += 6;



    const char *slash = strchr(rest, '/');
    if (slash == NULL) return -1;

    const char *at = strchr(rest, '@');

    if (at != NULL && at > slash) at = NULL;

    if (at == NULL) {
        // no credentials
        strcpy(u->user, "anonymous");
        strcpy(u->pass, "anonymous");
        // host
        strncpy(u->host, rest, slash - rest);
        u->host[slash - rest] = '\0';
        

        
    }
    
    else if (at != NULL && at < slash) {

        const char *two_points = strchr(rest, ':');

        if (two_points == NULL || two_points > at) return -1;

        strncpy(u->user, rest,two_points - rest);
        
        u->user[two_points - rest] = '\0';

        strncpy(u->pass, two_points + 1, at - two_points - 1);
        u->pass[at - two_points - 1] = '\0';
        
        strncpy(u->host, at + 1, slash - at -1);
        u->host[slash - at -1] = '\0';
    }
 
    else return -1;
    

        //
    strcpy(u->path, slash);

    return 0;
}
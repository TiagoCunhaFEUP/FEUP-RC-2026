#include "statistics.h"
#include <string.h>


Statistics stats = {0}; 

void print_statistics(const Statistics *stats)
{
    double t = (stats->endTime.tv_sec - stats->startTime.tv_sec)
         + (stats->endTime.tv_nsec - stats->startTime.tv_nsec) / 1e9;

    printf("\n--- Statistics ---\n");
    printf("Role: %s\n", stats->role);

    if (strcmp(stats->role, "tx") == 0)
    {
        printf("Total frames sent: %u\n", stats->totalFrames);
        printf("Total bytes sent: %u\n", stats->totalBytes);
        printf("Total timeouts: %u\n", stats->totalTimeouts);
    }
    else if (strcmp(stats->role, "rx") == 0)
    {
        printf("Total frames received: %u\n", stats->totalFrames);
        printf("Total bytes received: %u\n", stats->totalBytes);
        printf("Bad frames received: %u\n", stats->badFrames);
        printf("Total REJ sent: %u\n", stats->totalRej);
    }

    printf("Transfer time: %.2f seconds\n", t);
}
#include "statistics.h"
#include <string.h>

Statistics stats;

void print_statistics(const Statistics *stats)
{
    double elapsedTime = difftime(stats->endTime, stats->startTime);

    printf("\n--- Statistics ---\n");
    printf("Role: %s\n", stats->role);

    if (strcmp(stats->role, "tx") == 0)
    {
        printf("Total frames sent: %u\n", stats->totalFrames);
        printf("Total bytes sent: %ui\n", stats->totalBytes);
        printf("Total timeouts: %u\n", stats->totalTimeouts);
    }
    else if (strcmp(stats->role, "rx") == 0)
    {
        printf("Total frames received: %u\n", stats->totalFrames);
        printf("Total bytes received: %ui\n", stats->totalBytes);
        printf("Bad frames received: %u\n", stats->badFrames);
        printf("Total REJ sent: %u\n", stats->totalRej);
    }

    printf("Transfer time: %.2f seconds\n", elapsedTime);
}
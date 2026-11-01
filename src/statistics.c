#include "statistics.h"


void print_statistics(Statistics statistics) {
    printf("///////////// Statistics /////////////\n");
    printf("\n");
    printf("    Role: %s\n", statistics.role);
    printf("    Bad frames sent: %ui\n", statistics.totalFrames);
    printf("    Bad frames sent: %ui\n", statistics.totalBytes);
    printf("    Bad frames sent: %ui\n", statistics.frame_size);
    printf("    Bad frames sent: %ui\n", statistics.badFrames);
    printf("    Bad frames sent: %ui\n", statistics.totalRej);
    printf("    Bad frames sent: %ui\n", statistics.totalTimeouts);
    printf("    Bad frames sent: %ui\n", statistics.baudRate);
    printf("    Bad frames sent: %f\n", statistics.startTime);
    printf("    Bad frames sent: %f\n", statistics.endTime);
    printf("\n");
    printf("//////////////////////////////////////\n");
}
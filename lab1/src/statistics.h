#ifndef STATISTICS_H
#define STATISTICS_H

#include <time.h>
#include <stdio.h>
#include "link_layer.h"

typedef struct {
    unsigned int totalFrames; // total frames sent
    unsigned int totalBytes; // total bytes sent
    unsigned int frame_size; // payload size 
    unsigned int badFrames; // total bad frames
    unsigned int totalRej; // total rej sent 
    unsigned int totalTimeouts; // 
    unsigned int baudRate; // baudrate
    struct timespec startTime; // transfer start time 
    struct timespec endTime; // transfer end time
    const char* role; // used for rx and tx
    
} Statistics;

extern Statistics stats; 
void print_statistics(const Statistics *stats);
 
#endif
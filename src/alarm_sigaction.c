#include "alarm_sigaction.h"


// global variables used in link_layer.c

int alarmEnabled = FALSE;
int alarmCount = 0;


void alarmHandler(int signal)
{
    alarmEnabled = FALSE;
    alarmCount++;

    printf("Alarm #%d received\n", alarmCount);
}

// Alarm example using sigaction.
// This example shows how to configure an alarm using the sigaction function.
//
// Modified by: Eduardo Nuno Almeida [enalmeida@fe.up.pt]
//              Rui Prior [rcprior@fc.up.pt]

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define FALSE 0
#define TRUE 1

extern int alarmEnabled;
extern int alarmCount;

// Alarm function handler.
// This function will run whenever the signal SIGALRM is received.
void alarmHandler(int signal);
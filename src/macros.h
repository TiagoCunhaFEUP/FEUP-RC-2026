#ifndef MACROS_H
#define MACROS_H

#define N_TRIES 3
#define TIMEOUT 4

// MISC
#define _POSIX_SOURCE 1 // POSIX compliant source
#define SET_FRAME_SIZE 5
#define UA_FRAME_SIZE 5

// Connection establishment arrays
#define FLAG 0x7E
#define A_TX 0x03
#define A_RX 0x01
#define SET 0x03
#define UA 0x07
#define BCC1(a, c) ((a) ^ (c))


// Supervision frame
#define RR0 0XAA
#define RR1 0XAB
#define REJ0 0x54
#define REJ1 0x55
// Max packet Size 256 bytes
#define MAX_PACKET_SIZE 256

// codes
#define REJ 0
#define RR 1
#endif // MACROS_H
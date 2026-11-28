#ifndef MACROS_H
#define MACROS_H

#define N_TRIES 10
#define TIMEOUT 10

// MISC
#define _DEFAULT_SOURCE // POSIX compliant source
#define FRAME_SIZE 5

// Synchronisation
#define FLAG 0x7E

// Address field
#define A_TX 0x03
#define A_RX 0x01

// Supervision frames
#define SET 0x03
#define UA 0x07

// Information frames
#define I_FRAME_NR_0 0x00
#define I_FRAME_NR_1 0x80

// Receiver Ready
#define RR_0  0xAA
#define RR_1  0xAB

// Reject
#define REJ_0 0x54
#define REJ_1 0x55

// Connection termination
#define DISC 0x0B

// Error detection
#define BCC1(a, c) ((a) ^ (c))

// Application layer packet identification
#define START 0x01
#define DATA 0x02
#define END 0x03

// Control packet TLV
#define FILE_SIZE 0
#define FILE_NAME 1
#define FILE_TYPE 2

#endif //MACROS_H

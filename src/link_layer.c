// RCOM 2026/2027
//
// Link layer protocol implementation

#include "link_layer.h"
#include "serial_port.h"

#include <stdio.h>
#include <unistd.h>

// MISC
#define _POSIX_SOURCE 1 // POSIX compliant source
#define CONNECTION_FRAME_SIZE 5

// Connection establishment array
#define FLAG 0x7E
#define A_TX 0x03
#define A_RX 0x01
#define SET 0x03
#define UA 0x07
#define BCC1(a, c) ((a) ^ (c))

enum state_machine
{
    initial_flag_state,
    address_state,
    control_state,
    xor_state,
    final_flag_state,
    end_loop
} ;
////////////////////////////////////////////////
// LLOPEN
////////////////////////////////////////////////
int llOpenTx(LinkLayer llParameters)
{
    // ----------------------------------------------------
    // This example code shows how to open the serial port and send a string.
    // TODO: Adapt and extend this code according to the specifications of the project.
    // ----------------------------------------------------

    if (openSerialPort(llParameters.serialPort, llParameters.baudRate) < 0)
    {
        perror("openSerialPort");
        return -1;
    }

    printf("Serial port %s opened\n", llParameters.serialPort);

    // Create string to send
    unsigned char connection_frame[CONNECTION_FRAME_SIZE];

    connection_frame[0] = FLAG;
    connection_frame[1] = A_TX;
    connection_frame[2] = SET;
    connection_frame[3] = BCC1(A_TX, SET);
    connection_frame[4] = FLAG;

    int bytes = writeBytesSerialPort(connection_frame, CONNECTION_FRAME_SIZE);
    printf("%d bytes written to serial port\n", bytes);

    // Wait until all bytes have been written to the serial port
    sleep(1);

    // Close serial port
    if (closeSerialPort() < 0)
    {
        perror("closeSerialPort");
        return -1;
    }

    printf("Serial port %s closed\n", llParameters.serialPort);

    return 0;
}

int llOpenRx(LinkLayer llParameters)
{
    // ----------------------------------------------------
    // This example code shows how to open the serial port and receive a string.
    // TODO: Adapt and extend this code according to the specifications of the project.
    // ----------------------------------------------------

    if (openSerialPort(llParameters.serialPort, llParameters.baudRate) < 0)
    {
        perror("openSerialPort");
        return -1;
    }

    printf("Serial port %s opened\n", llParameters.serialPort);

    // Read from serial port until the 'z' char is received.

    // NOTE: This while() cycle is a simple example showing how to read from the serial port.
    // It must be changed in order to respect the specifications of the protocol indicated in the Lab guide.

    // TODO: Save the received bytes in a buffer array and print it at the end of the program.
    enum state_machine current_state = initial_flag_state;
    // volatile int STOP = FALSE;
    int nBytesBuf = 0;

    while (current_state != end_loop)
    {
        // Read one byte from serial port.
        // NOTE: You must check how many bytes were actually read by reading the return value.
        // In this example, we assume that the byte is always read, which may not be true.
        unsigned char byte;
        int bytes = readByteSerialPort(&byte);
        nBytesBuf += bytes;

        printf("Byte received: 0x%02X\n", byte);

        switch (current_state)
        {
        case initial_flag_state:
            if (byte == FLAG) {
                current_state = address_state;
            }
            break;
        
        case address_state:
            if (byte == A_TX)
            {
                current_state = control_state;
            }
            break;

        case control_state:
            if (byte == SET)
            {
                current_state = xor_state;
            }
            break;

        case xor_state:
            if (byte == BCC1(A_TX, SET))
            {
                current_state = final_flag_state;
            }
            break;
        
        case final_flag_state:
            if (byte == FLAG) 
            {
                current_state = end_loop;
                printf("Ended state machine. Last state reached.\n");
            }
            break;
        default:
            printf("Impossible state reached.\n");
            break;
        }
    }

    printf("Total bytes received: %d\n", nBytesBuf);

    // Close serial port
    if (closeSerialPort() < 0)
    {
        perror("closeSerialPort");
        return -1;
    }

    printf("Serial port %s closed\n", llParameters.serialPort);

    return 0;
}

////////////////////////////////////////////////
// LLSEND
////////////////////////////////////////////////
int llSend(const unsigned char *buf, int bufSize)
{
    // TODO: Implement this function

    return 0;
}

////////////////////////////////////////////////
// LLRECEIVE
////////////////////////////////////////////////
int llReceive(unsigned char *packet)
{
    // TODO: Implement this function

    return 0;
}

////////////////////////////////////////////////
// LLCLOSE
////////////////////////////////////////////////
int llCloseTx()
{
    // TODO: Implement this function

    return 0;
}

int llCloseRx()
{
    // TODO: Implement this function

    return 0;
}

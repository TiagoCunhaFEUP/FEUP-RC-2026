// RCOM 2026/2027
//
// Link layer protocol implementation

#include "link_layer.h"
#include "serial_port.h"
#include "alarm_sigaction.h"

#include <stdio.h>
#include <unistd.h>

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

enum state_machine
{
    OTHER_RCVD,
    FLAG_RCVD,
    A_RCVD,
    C_RCVD,
    BCC_RCVD
};



////////////////////////////////////////////////
// LLOPEN
////////////////////////////////////////////////
int llOpenTx(LinkLayer llParameters)
{

    

    if (openSerialPort(llParameters.serialPort, llParameters.baudRate) < 0)
    {
        perror("openSerialPort");
        return -1;
    } 

    printf("Serial port %s opened\n", llParameters.serialPort);

    // Send SET frame
    unsigned char set_frame[SET_FRAME_SIZE];

    set_frame[0] = FLAG;
    set_frame[1] = A_TX;
    set_frame[2] = SET;
    set_frame[3] = BCC1(A_TX, SET);
    set_frame[4] = FLAG;

    
    
    // alarm configuration
    
    struct sigaction act = {0};
    act.sa_handler = &alarmHandler;
    if (sigaction(SIGALRM, &act, NULL) == -1)
    {
        perror("sigaction");
        exit(1);
    }

    printf("Alarm configured\n");


// -----------------------------------------------

    alarmCount = 0;
    alarmEnabled = TRUE;
    
    int frame_received = FALSE;

    while (!frame_received && alarmCount < 4) {
        
        int bytes = writeBytesSerialPort(set_frame, SET_FRAME_SIZE);

        /* if (bytes < 0)
        {
        perror("writeBytesSerialPort");
        closeSerialPort();
        return -1;
        } */

        if (bytes != SET_FRAME_SIZE)
        {
            printf("SET frame was not completely sent.\n");
            closeSerialPort();
            return -1;
        }

        printf("%d bytes written to serial port\n", bytes);

        alarm(3);
        alarmEnabled = TRUE;

        
        // Receive UA frame
        enum state_machine state = OTHER_RCVD;
        
        

        while (!frame_received && alarmEnabled)
        {
            // Read one byte from serial port.
            // Check how many bytes were actually read by reading the return value.
            unsigned char byte;
            int bytes = readByteSerialPort(&byte);
            
            
            // This piece of code makes the code not work -> It prints the message " readByteSerialPort: Interrupted system call "
           /* if (bytes < 0)
            {
                perror("readByteSerialPort");
                if (closeSerialPort() < 0)
                    perror("closeSerialPort");
                return -1;
            } */

            if (bytes == 0)
                 continue;

            if (bytes > 0)
            {
                printf("Byte received: 0x%02X\n", byte);
            }
            

            switch (state)
            {
            case OTHER_RCVD:
                if (byte == FLAG)
                    state = FLAG_RCVD;
                break;

            case FLAG_RCVD:
                if (byte == A_RX)
                    state = A_RCVD;
                else if (byte != FLAG)
                    state = OTHER_RCVD;
                break;

            case A_RCVD:
                if (byte == UA)
                    state = C_RCVD;
                else if (byte == FLAG)
                    state = FLAG_RCVD;
                else
                    state = OTHER_RCVD;
                break;

            case C_RCVD:
                if (byte == BCC1(A_RX, UA))
                    state = BCC_RCVD;
                else if (byte == FLAG)
                    state = FLAG_RCVD;
                else
                    state = OTHER_RCVD;
                break;

            case BCC_RCVD:
                if (byte == FLAG)
                {
                    frame_received = TRUE;
                    
                }
                else
                    state = OTHER_RCVD;
                break;
            }
            if ( state == BCC_RCVD && frame_received)
            {
                printf("UA frame correctly received.\n");
                alarm(0); // turn off alarm
            } 
            
        }
    }
    
    printf("alarmCount = %i\n",alarmCount);
    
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
    if (openSerialPort(llParameters.serialPort, llParameters.baudRate) < 0)
    {
        perror("openSerialPort");
        return -1;
    }

    printf("Serial port %s opened\n", llParameters.serialPort);

    // Receive SET frame
    enum state_machine state = OTHER_RCVD;
    int frame_received = FALSE;

    while (!frame_received )
    {
        // Read one byte from serial port.
        // Check how many bytes were actually read by reading the return value.
        unsigned char byte;
        int bytes = readByteSerialPort(&byte);

        if (bytes < 0)
        {
            perror("readByteSerialPort");
            if (closeSerialPort() < 0)
                perror("closeSerialPort");
            return -1;
        }

        if (bytes == 0)
            continue;

        printf("Byte received: 0x%02X\n", byte);

        switch (state)
        {
        case OTHER_RCVD:
            if (byte == FLAG)
                state = FLAG_RCVD;
            break;

        case FLAG_RCVD:
            if (byte == A_TX)
                state = A_RCVD;
            else if (byte != FLAG)
                state = OTHER_RCVD;
            break;

        case A_RCVD:
            if (byte == SET)
                state = C_RCVD;
            else if (byte == FLAG)
                state = FLAG_RCVD;
            else
                state = OTHER_RCVD;
            break;

        case C_RCVD:
            if (byte == BCC1(A_TX, SET))
                state = BCC_RCVD;
            else if (byte == FLAG)
                state = FLAG_RCVD;
            else
                state = OTHER_RCVD;
            break;

        case BCC_RCVD:
            if (byte == FLAG)
                frame_received = TRUE;
            else
                state = OTHER_RCVD;
            break;
        }
    }

    printf("SET frame correctly received.\n");

    // Send UA frame
    unsigned char ua_frame[UA_FRAME_SIZE];

    ua_frame[0] = FLAG;
    ua_frame[1] = A_RX;
    ua_frame[2] = UA;
    ua_frame[3] = BCC1(A_RX, UA);
    ua_frame[4] = FLAG;

    int bytes = writeBytesSerialPort(ua_frame, UA_FRAME_SIZE);

    if (bytes < 0)
    {
        perror("writeBytesSerialPort");
        closeSerialPort();
        return -1;
    }

    if (bytes != UA_FRAME_SIZE)
    {
        printf("UA frame was not completely sent.\n");
        closeSerialPort();
        return -1;
    }

    printf("%d bytes written to serial port\n", bytes);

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

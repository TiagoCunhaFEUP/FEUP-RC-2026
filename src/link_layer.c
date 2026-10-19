// RCOM 2026/2027
//
// Link layer protocol implementation

#include "link_layer.h"
#include "serial_port.h"
#include "macros.h"

#include <signal.h>
#include <stdio.h>
#include <unistd.h>



int alarmEnabled = FALSE;
int alarmCount = 0;
unsigned char current_frame = 0; // USED TO count what frame I am (0/1 (?))
unsigned char frame_received;

enum state_machine
{
    OTHER_RCVD,
    FLAG_RCVD,
    A_RCVD,
    C_RCVD,
    BCC_RCVD
};

enum I_frame_state_machine
{
    STATE_0,
    STATE_1,
    STATE_2,
    STATE_3,
    STATE_4,
    STATE_5
};

int expectedNumber = 0; // used in response frames

void alarmHandler(int signal)
{
    alarmEnabled = FALSE;
    alarmCount++;
    printf("Alarm #%d received\n", alarmCount);
}

////////////////////////////////////////////////
// LLOPEN
////////////////////////////////////////////////
int llOpenTx(LinkLayer llParameters)
{
    alarmCount = 0;
    
    if (openSerialPort(llParameters.serialPort, llParameters.baudRate) < 0)
    {
        perror("openSerialPort");
        return -1;
    }

    printf("\nSerial port %s opened\n", llParameters.serialPort);

    // Configure SIGALRM
    struct sigaction act = {0};
    act.sa_handler = &alarmHandler;

    if (sigaction(SIGALRM, &act, NULL) == -1)
    {
        perror("sigaction");
        closeSerialPort();
        return -1;
    }

    printf("Alarm configured\n");

    // Send SET frame
    unsigned char set_frame[SET_FRAME_SIZE];

    set_frame[0] = FLAG;
    set_frame[1] = A_TX;
    set_frame[2] = SET;
    set_frame[3] = BCC1(A_TX, SET);
    set_frame[4] = FLAG;

    int frame_received = FALSE;

    while (!frame_received && alarmCount < 3)
    {
        int bytes = writeBytesSerialPort(set_frame, SET_FRAME_SIZE);

        if (bytes < 0)
        {
            perror("writeBytesSerialPort");
            closeSerialPort();
            return -1;
        }

        if (bytes != SET_FRAME_SIZE)
        {
            printf("SET frame was not completely sent.\n");
            closeSerialPort();
            return -1;
        }

        printf("%d bytes written to serial port\n", bytes);

        // Start 3-second alarm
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
                    frame_received = TRUE;
                else
                    state = OTHER_RCVD;
                break;
            }
        }

        alarm(0);
        alarmEnabled = FALSE;
    }

    if (frame_received)
    {
        printf("UA frame correctly received.\n");
        printf("Serial port %s closed\n", llParameters.serialPort);
        return 0;
    }

    printf("Timeout waiting for UA.\n");

    // Close serial port
    if (closeSerialPort() < 0)
    {
        perror("closeSerialPort");
        return -1;
    }

    return -1;
}

int llOpenRx(LinkLayer llParameters)
{
    if (openSerialPort(llParameters.serialPort, llParameters.baudRate) < 0)
    {
        perror("openSerialPort");
        return -1;
    }

    printf("\nSerial port %s opened\n", llParameters.serialPort);

    // Receive SET frame
    enum state_machine state = OTHER_RCVD;
    int frame_received = FALSE;

    while (!frame_received)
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


    int index = 0;

    unsigned char a;
    unsigned char c;
    unsigned char bcc1;

    int i_frame_received = FALSE;
    int i_frame_validated = FALSE;

    enum I_frame_state_machine state = STATE_0;
    
    while (!i_frame_validated) 
    {    
        

        while (!i_frame_received && state != STATE_5)
        {

            unsigned char byte;
            int bytes = readByteSerialPort(&byte);

            if (bytes < 0)
            {
                perror("readByteSerialPort");
                if (closeSerialPort() < 0)
                    perror("closeSerialPort");
                return -1;
            }

            if (bytes == 0) continue;

            switch (state)
            {
            case STATE_0:
                if (byte == FLAG)
                {
                    state = STATE_1;
                }
                break;
            case STATE_1:
                if (byte != FLAG)
                {
                    a = byte;
                    state = STATE_2;
                }
                break;
            case STATE_2:
                    c = byte;
                    frame_received = (c >> 7);
                    state = STATE_3;
                break;
            case STATE_3:
                bcc1 = byte;
                if (bcc1 == BCC1(a, c)) // header
                    {
                        state = STATE_4;
                    }
                else
                {
                    state = STATE_0;
                }
                break;
            case STATE_4:
                if (byte == FLAG)
                {
                    state = STATE_5;
                    i_frame_received = TRUE;
                    
                } else { 
                    if (byte == 0x7d) { // byte destuffing
                        
                        unsigned char next_byte;
                        int bytes = readByteSerialPort(&next_byte);

                        if (bytes < 0)
                        {
                            perror("readByteSerialPort");
                            if (closeSerialPort() < 0)
                                perror("closeSerialPort");
                            return -1;
                        }

                        if (bytes == 0) while (bytes == 0) { // used in case no byte is read 
                            bytes = readByteSerialPort(&next_byte);
                             if (bytes < 0)
                            {
                                perror("readByteSerialPort");
                                if (closeSerialPort() < 0)
                                    perror("closeSerialPort");
                                return -1;
                            }
                        }

                        if (next_byte == 0x5e) {
                            packet[index++] = 0x7e;
                        } else if (next_byte == 0x5d) {
                            packet[index++] = 0x7d;
                        } else {
                            printf("Invalid byte stuffing.\n");
                            index = 0;
                            state = STATE_0;
                        } 
                    } else packet[index++] = byte; // in case byte received is not a FLAG 
                }
                break;
            default:
                printf("Reached impossible state.\n");
                return -1;
            }
        }

        if (index == 0) {
            printf("I Frame did not send BCC2. Invalid.\n");
            state = STATE_0;
            index = 0;
            i_frame_received = FALSE;
        } else {

            if (!i_frame_validated) {


                unsigned char bcc2_received = packet[index - 1]; // last byte inside of packet is bcc2
                unsigned char bcc2_calculated = packet[0];
                for (unsigned char i = 1; i < index -1; i++) {
                    bcc2_calculated ^= packet[i]; 
                }
                if (bcc2_calculated == bcc2_received) {
                    // bcc2 validated
                    printf("BCC2 is validated.\n");

                    if (frame_received == current_frame) {
                        i_frame_validated = TRUE; // exits loop
                        current_frame = (current_frame) ? 0: 1;
                        sendSupervisionFrameRx(&current_frame, RR);
                        
                    } else {
                        sendSupervisionFrameRx(&current_frame, RR);
                    }

                } else {
                    printf("BCC2 is invalid. Discarding information.\n"); // send REJ(current_frame)
                    state = STATE_0;
                    index = 0;
                    i_frame_received = FALSE;
                    
                    sendSupervisionFrameRx(&current_frame, REJ);
                }

            }
        }
    }

    // after packet is formed. We must send the response


    return (index -1); // return payload size 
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


int sendSupervisionFrameRx(unsigned char *expectedNumber, int status) { // status indicates if its a RR or a REJ - 0 -> RR, 1 -> REJ 
    unsigned char s_frame[5];
    
    s_frame[0] = FLAG;
    s_frame[1] = A_RX;
    if (!status) {
        s_frame[2] = (*expectedNumber) ? RR1 : RR0;
    } else {
        s_frame[2] = (*expectedNumber) ? REJ1 : REJ0;
    }
    s_frame[3] = s_frame[1] ^ s_frame[2];
    
    s_frame[4] = FLAG;
    return writeBytesSerialPort(s_frame,5);
}
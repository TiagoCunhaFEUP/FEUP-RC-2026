// RCOM 2026/2027
//
// Link layer protocol implementation

#include "link_layer.h"
#include "serial_port.h"
#include "statistics.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "macros.h"

static int alarmEnabled = FALSE;
static int alarmCount = 0;

// Transmitter's sequence number for I-frames
static int sequenceNumber = 0;
// Receiver's next expected I-frame sequence number
static int expectedNumber = 0;

/**
 * Handle SIGALRM signals by disabling the alarm flag and incrementing
 * the timeout counter.
 *
 * @param signal Signal number received.
 */
static void alarmHandler(int signal)
{
    alarmEnabled = FALSE;
    alarmCount++;
    printf("Alarm #%d received\n", alarmCount);
}

/**
 * Build a 5-byte control frame.
 *
 * @param frame Buffer where the frame will be stored.
 * @param address Frame address field.
 * @param control Frame control field.
 */
static void buildFrame(unsigned char* frame, unsigned char address, unsigned char control)
{
    frame[0] = FLAG;
    frame[1] = address;
    frame[2] = control;
    frame[3] = BCC1(address, control);
    frame[4] = FLAG;
}

/**
 * Send a complete frame through the serial port.
 *
 * @param frame Frame to transmit.
 * @param frameSize Size of the frame in bytes.
 * @return 0 on success or -1 on error.
 */
static int sendFrame(const unsigned char* frame, int frameSize)
{
    int bytes = writeBytesSerialPort(frame, frameSize);

    if (bytes < 0)
    {
        perror("writeBytesSerialPort");
        return -1;
    }

    if (bytes != frameSize)
    {
        fprintf(stderr, "Frame was not completely sent.\n");
        return -1;
    }

    return 0;
}

/**
 * Process one byte of an incoming control frame using a state machine.
 *
 * Updates the current state according to the received byte and checks
 * whether a complete frame with the expected address and control fields
 * has been received.
 *
 * @param state Pointer to the current state machine state.
 * @param byte Byte received from the serial port.
 * @param expectedAddress Expected address field.
 * @param expectedControl Expected control field.
 * @return TRUE if a complete valid control frame was received, FALSE otherwise.
 */
static int processControlFrameByte(
    enum state_machine* state,
    unsigned char byte,
    unsigned char expectedAddress,
    unsigned char expectedControl)
{
    switch (*state)
    {
    case OTHER:
        if (byte == FLAG)
            *state = FLAG_RCVD;
        break;

    case FLAG_RCVD:
        if (byte == expectedAddress)
            *state = A_RCVD;
        else if (byte != FLAG)
            *state = OTHER;
        break;

    case A_RCVD:
        if (byte == expectedControl)
            *state = C_RCVD;
        else if (byte == FLAG)
            *state = FLAG_RCVD;
        else
            *state = OTHER;
        break;

    case C_RCVD:
        if (byte == BCC1(expectedAddress, expectedControl))
            *state = BCC_RCVD;
        else if (byte == FLAG)
            *state = FLAG_RCVD;
        else
            *state = OTHER;
        break;

    case BCC_RCVD:
        if (byte == FLAG)
        {
            *state = OTHER;
            return TRUE;
        }
        *state = OTHER;
        break;
    }

    return FALSE;
}

/**
 * Send a supervision frame (RR or REJ) from the receiver.
 *
 * Selects the appropriate control field according to the expected sequence
 * number and requested supervision status.
 *
 * @param expectedNumber Sequence number expected by the receiver.
 * @param status Supervision status: 0 for RR, 1 for REJ.
 * @return 0 on success or -1 on error.
 */
static int sendSupervisionFrameRx(int expectedNumber, int status)
{
    // status indicates whether to send RR (0) or REJ (1).
    unsigned char s_frame[5];

    s_frame[0] = FLAG;
    s_frame[1] = A_TX;

    if (!status)
    {
        s_frame[2] = (expectedNumber) ? RR_1 : RR_0;
    }
    else
    {
        s_frame[2] = (expectedNumber) ? REJ_1 : REJ_0;
    }

    s_frame[3] = s_frame[1] ^ s_frame[2];
    s_frame[4] = FLAG;

    return sendFrame(s_frame, 5);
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
    unsigned char set_frame[FRAME_SIZE];

    buildFrame(set_frame, A_TX, SET);

    int frame_received = FALSE;

    while (!frame_received && alarmCount < llParameters.nRetransmissions)
    {
        if (sendFrame(set_frame, FRAME_SIZE) < 0)
        {
            closeSerialPort();
            return -1;
        }

        // Start timeout
        alarm(llParameters.timeout);
        alarmEnabled = TRUE;

        // Receive UA frame
        enum state_machine state = OTHER;

        while (!frame_received && alarmEnabled)
        {
            // Read one byte from serial port
            // Check how many bytes were actually read by reading the return value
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

            if (processControlFrameByte(&state, byte, A_TX, UA))
                frame_received = TRUE;
        }

        alarm(0);
        alarmEnabled = FALSE;
    }

    if (frame_received)
    {
        printf("Connection established\n");
        return 0;
    }

    printf("Connection failed: maximum retries waiting for UA reached.\n");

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

    struct sigaction act = {0};
    act.sa_handler = &alarmHandler;

    if (sigaction(SIGALRM, &act, NULL) == -1)
    {
        perror("sigaction");
        closeSerialPort();
        return -1;
    }

    printf("Alarm configured\n");

    // Receive SET frame
    enum state_machine state = OTHER;
    int frame_received = FALSE;

    while (!frame_received)
    {
        // Read one byte from serial port
        // Check how many bytes were actually read by reading the return value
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

        if (processControlFrameByte(&state, byte, A_TX, SET))
        {
            printf("SET frame received.\n");
            frame_received = TRUE;
        }
    }

    // Send UA frame
    unsigned char ua_frame[FRAME_SIZE];

    buildFrame(ua_frame, A_TX, UA);

    if (sendFrame(ua_frame, FRAME_SIZE) < 0)
    {
        closeSerialPort();
        return -1;
    }

    printf("UA frame sent. Connection established.\n");

    return 0;
}

////////////////////////////////////////////////
// LLSEND
////////////////////////////////////////////////
int llSend(const unsigned char* buf, int bufSize)
{
    // Building the transmission packets from the data array
    if (buf == NULL || bufSize <= 0 || bufSize > MAX_PAYLOAD_SIZE)
        return -1;
    
    alarmCount = 0;

    int frameSize = bufSize + 6;

    unsigned char* i_frame = malloc(frameSize);

    if (i_frame == NULL)
        return -1;

    i_frame[0] = FLAG;
    i_frame[1] = A_TX;
    i_frame[2] = sequenceNumber == 0 ? I_FRAME_NR_0 : I_FRAME_NR_1;
    i_frame[3] = BCC1(i_frame[1], i_frame[2]);

    unsigned char bcc2 = 0;
    for (int i = 0; i < bufSize; i++)
    {
        i_frame[4 + i] = buf[i];
        bcc2 ^= buf[i];
    }

    i_frame[4 + bufSize] = bcc2;
    i_frame[5 + bufSize] = FLAG;

    int stuffedFrameSize = 2 * bufSize + 7;

    unsigned char* stuffedIFrame = malloc(stuffedFrameSize);

    if (stuffedIFrame == NULL)
    {
        free(i_frame);
        return -1;
    }

    stuffedIFrame[0] = i_frame[0];
    int stuffedIndex = 1;
    stuffedIFrame[stuffedIndex++] = i_frame[1];
    stuffedIFrame[stuffedIndex++] = i_frame[2];
    stuffedIFrame[stuffedIndex++] = i_frame[3];

    // Byte stuffing from the first data packet to the BCC2 byte
    for (int i = 4; i <= 4 + bufSize; i++)
    {
        if (i_frame[i] == FLAG)
        {
            stuffedIFrame[stuffedIndex++] = 0x7D;
            stuffedIFrame[stuffedIndex++] = 0x5E;
        }
        else if (i_frame[i] == 0x7D)
        {
            stuffedIFrame[stuffedIndex++] = 0x7D;
            stuffedIFrame[stuffedIndex++] = 0x5D;
        }
        else stuffedIFrame[stuffedIndex++] = i_frame[i];
    }

    stuffedIFrame[stuffedIndex++] = i_frame[5 + bufSize];

    // Packet transmission
    int frameAccepted = FALSE;
    int acknowledgementReceived = FALSE;

    while (!frameAccepted && alarmCount < N_TRIES)
    {
        if (sendFrame(stuffedIFrame, stuffedIndex) < 0)
        {
            free(i_frame);
            free(stuffedIFrame);
            return -1;
        }

        printf("I-frame sent successfully (%d bytes).\n", stuffedIndex);

        stats.totalBytes += stuffedIndex;

        // Acknowledgement
        enum state_machine state = OTHER;
        unsigned char controlByte = 0;

        acknowledgementReceived = FALSE;

        alarm(TIMEOUT);
        alarmEnabled = TRUE;

        while (!acknowledgementReceived && alarmEnabled)
        {
            unsigned char byte;
            int bytes = readByteSerialPort(&byte);

            if (bytes < 0)
            {
                perror("readByteSerialPort");
                alarm(0);
                alarmEnabled = FALSE;
                free(i_frame);
                free(stuffedIFrame);
                return -1;
            }

            if (bytes == 0)
                continue;

            switch (state)
            {
            case OTHER:
                if (byte == FLAG)
                    state = FLAG_RCVD;
                break;

            case FLAG_RCVD:
                if (byte == A_TX)
                    state = A_RCVD;
                else if (byte != FLAG)
                    state = OTHER;
                break;

            case A_RCVD:
                if (byte == RR_0 || byte == RR_1 ||
                    byte == REJ_0 || byte == REJ_1)
                {
                    controlByte = byte;
                    state = C_RCVD;
                }
                else state = OTHER;
                break;

            case C_RCVD:
                if (byte == BCC1(A_TX, controlByte))
                {
                    state = BCC_RCVD;
                }
                else state = OTHER;
                break;

            case BCC_RCVD:
                if (byte == FLAG)
                {
                    if (controlByte == (sequenceNumber == 0 ? RR_1 : RR_0))
                    {
                        // Expected RR: frame accepted
                        printf("RR_%d received. I-frame acknowledged.\n", sequenceNumber == 0 ? 1 : 0);
                        acknowledgementReceived = TRUE;
                        frameAccepted = TRUE;
                    }
                    else if (controlByte == (sequenceNumber == 0 ? REJ_0 : REJ_1))
                    {
                        // Expected REJ: increment retry counter and retransmit
                        acknowledgementReceived = TRUE;
                        alarmCount++;
                        printf("REJ received. Retransmitting I-frame.\n");
                    }
                    else
                    {
                        // Unexpected RR/REJ: ignore and keep waiting
                        state = OTHER;
                    }
                }
                else state = OTHER;
                break;
            }
        }

        alarm(0);
        alarmEnabled = FALSE;

        if (frameAccepted)
        {
            sequenceNumber = 1 - sequenceNumber;
            free(i_frame);
            free(stuffedIFrame);
            return bufSize;
        }
    }

    printf("Transmission failed: maximum retries reached.\n");

    free(i_frame);
    free(stuffedIFrame);
    return -1;
}

////////////////////////////////////////////////
// LLRECEIVE
////////////////////////////////////////////////
int llReceive(unsigned char* packet)
{
    if (packet == NULL)
        return -1;

    alarmCount = 0;

    int index = 0;

    unsigned char a;
    unsigned char c;
    unsigned char bcc1;

    int i_frame_received = FALSE;
    int i_frame_validated = FALSE;
    int escapePending = FALSE;

    enum state_machine state = OTHER;

    while (!i_frame_validated && alarmCount < N_TRIES)
    {
        alarm(TIMEOUT);
        alarmEnabled = TRUE;

        while (!i_frame_received && alarmEnabled)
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
            case OTHER:
                if (byte == FLAG)
                {
                    state = FLAG_RCVD;
                }
                break;
            case FLAG_RCVD:
                if (byte != FLAG)
                {
                    a = byte;
                    state = A_RCVD;
                }
                break;
            case A_RCVD:
                c = byte;
                state = C_RCVD;
                break;
            case C_RCVD:
                bcc1 = byte;
                if (a == A_TX && (c == I_FRAME_NR_0 || c == I_FRAME_NR_1) && bcc1 == BCC1(a, c))
                {
                    state = BCC_RCVD;
                }
                else
                {
                    state = OTHER;
                    index = 0;
                    escapePending = FALSE;
                }
                break;
            case BCC_RCVD:
                if (byte == FLAG)
                {
                    if (escapePending)
                    {
                        // FLAG cannot follow an incomplete escape sequence
                        printf("Invalid byte stuffing.\n");
                        state = OTHER;
                        index = 0;
                        i_frame_received = FALSE;
                        escapePending = FALSE;
                    }
                    else
                    {
                        i_frame_received = TRUE;
                    }
                }
                else if (escapePending)
                {
                    // Decode the byte following the escape character
                    if (byte == 0x5E)
                    {
                        if (index >= MAX_PAYLOAD_SIZE + 1)
                        {
                            printf("Received frame exceeds maximum size.\n");
                            state = OTHER;
                            index = 0;
                            i_frame_received = FALSE;
                        }
                        else
                        {
                            packet[index++] = 0x7E;
                        }
                    }
                    else if (byte == 0x5D)
                    {
                        if (index >= MAX_PAYLOAD_SIZE + 1)
                        {
                            printf("Received frame exceeds maximum size.\n");
                            state = OTHER;
                            index = 0;
                            i_frame_received = FALSE;
                        }
                        else
                        {
                            packet[index++] = 0x7D;
                        }
                    }
                    else
                    {
                        printf("Invalid byte stuffing.\n");
                        state = OTHER;
                        index = 0;
                        i_frame_received = FALSE;
                    }

                    escapePending = FALSE;
                }
                else if (byte == 0x7D)
                {
                    // The next byte must be destuffed
                    escapePending = TRUE;
                }
                else
                {
                    if (index >= MAX_PAYLOAD_SIZE + 1)
                    {
                        printf("Received frame exceeds maximum size.\n");
                        state = OTHER;
                        index = 0;
                        i_frame_received = FALSE;
                        escapePending = FALSE;
                    }
                    else
                    {
                        packet[index++] = byte;
                    }
                }
                break;
            }
        }

        if (!alarmEnabled && !i_frame_received)
        {
            printf("Timeout waiting for I-frame.\n");
            state = OTHER;
            index = 0;
            escapePending = FALSE;
            continue;
        }

        alarm(0);
        alarmEnabled = FALSE;

        if (index < 2)
        {
            printf("Invalid I-frame: missing payload or BCC2.\n");
            state = OTHER;
            index = 0;
            i_frame_received = FALSE;
            escapePending = FALSE;
        }
        else
        {
            if (!i_frame_validated)
            {
                unsigned char bcc2_received = packet[index - 1]; // last byte inside of packet is bcc2
                unsigned char bcc2_calculated = packet[0];
                for (int i = 1; i < index - 1; i++)
                {
                    bcc2_calculated ^= packet[i];
                }
                if (bcc2_calculated == bcc2_received)
                {
                    printf("BCC2 valid. Received %d bytes.\n", index - 1);

                    stats.totalBytes += index -1;

                    int receivedNumber = (c == I_FRAME_NR_0) ? 0 : 1;

                    if (receivedNumber == expectedNumber)
                    {
                        // New I-frame: acknowledge the next expected frame
                        int nextNumber = 1 - expectedNumber;

                        if (sendSupervisionFrameRx(nextNumber, 0) < 0)
                        {
                            perror("Failed to send RR frame");
                            return -1;
                        }

                        printf("RR_%d sent.\n", nextNumber);

                        expectedNumber = nextNumber;
                        i_frame_validated = TRUE;
                    }
                    else
                    {
                        // Duplicate I-frame: acknowledge the frame still expected
                        printf("Duplicate I-frame. Discarding information.\n");

                        if (sendSupervisionFrameRx(expectedNumber, 0) < 0)
                        {
                            perror("Failed to send RR frame");
                            return -1;
                        }

                        state = OTHER;
                        index = 0;
                        i_frame_received = FALSE;
                        escapePending = FALSE;
                    }
                }
                else
                {
                    alarmCount++;
                    printf("BCC2 invalid. Sending REJ #%d.\n", alarmCount);

                    if (sendSupervisionFrameRx(expectedNumber, 1) < 0)
                    {
                        perror("Failed to send REJ frame");
                        return -1;
                    }

                    state = OTHER;
                    index = 0;
                    i_frame_received = FALSE;
                    escapePending = FALSE;
                }
            }
        }
    }
    if (!i_frame_validated)
    {
        printf("Reception failed: maximum retries reached.\n");
        return -1;
    }

    return index - 1; // Return payload size, excluding BCC2.
}

////////////////////////////////////////////////
// LLCLOSE
////////////////////////////////////////////////
int llCloseTx()
{
    alarmCount = 0;

    // Build DISC frame
    unsigned char disc_frame[FRAME_SIZE];

    buildFrame(disc_frame, A_TX, DISC);

    int frame_received = FALSE;

    while (!frame_received && alarmCount < N_TRIES)
    {
        if (sendFrame(disc_frame, FRAME_SIZE) < 0)
        {
            closeSerialPort();
            return -1;
        }

        printf("DISC frame sent.\n");

        // Start timeout
        alarm(TIMEOUT);
        alarmEnabled = TRUE;

        enum state_machine state = OTHER;

        while (!frame_received && alarmEnabled)
        {
            // Read one byte from serial port
            // Check how many bytes were actually read by reading the return value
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

            if (processControlFrameByte(&state, byte, A_RX, DISC))
                frame_received = TRUE;
        }

        alarm(0);
        alarmEnabled = FALSE;
    }

    if (frame_received)
    {
        printf("DISC frame received.\n");

        // Send UA frame
        unsigned char ua_frame[FRAME_SIZE];

        buildFrame(ua_frame, A_RX, UA);

        if (sendFrame(ua_frame, FRAME_SIZE) < 0)
        {
            closeSerialPort();
            return -1;
        }

        printf("UA frame sent.\n");

        printf("Closing serial port.\n");

        if (closeSerialPort() < 0)
        {
            perror("closeSerialPort");
            return -1;
        }

        printf("Connection closed.\n");

        return 0;
    }

    printf("Disconnection failed: maximum retries reached.\n");

    // Close serial port
    if (closeSerialPort() < 0)
    {
        perror("closeSerialPort");
        return -1;
    }

    return -1;
}

int llCloseRx()
{
    alarmCount = 0;

    enum state_machine state = OTHER;
    int frame_received = FALSE;

    printf("Waiting for DISC.\n");

    while (!frame_received && alarmCount < N_TRIES)
    {
        // Start timeout
        alarm(TIMEOUT);
        alarmEnabled = TRUE;

        while (!frame_received && alarmEnabled)
        {
            // Read one byte from serial port
            unsigned char byte;
            int bytes = readByteSerialPort(&byte);

            if (bytes < 0)
            {
                perror("readByteSerialPort");
                alarm(0);

                if (closeSerialPort() < 0)
                    perror("closeSerialPort");

                return -1;
            }

            if (bytes == 0)
                continue;

            if (processControlFrameByte(&state, byte, A_TX, DISC))
                frame_received = TRUE;
        }

        // Cancel timeout
        alarm(0);
        alarmEnabled = FALSE;
    }

    if (!frame_received)
    {
        printf("Timeout waiting for DISC frame.\n");

        if (closeSerialPort() < 0)
            perror("closeSerialPort");

        return -1;
    }

    printf("DISC frame received.\n");

    alarmCount = 0;

    // Send DISC frame
    unsigned char disc_frame[FRAME_SIZE];

    buildFrame(disc_frame, A_RX, DISC);

    alarm(0);
    frame_received = FALSE;

    while (!frame_received && alarmCount < N_TRIES)
    {
        int bytes = writeBytesSerialPort(disc_frame, FRAME_SIZE);

        if (bytes < 0)
        {
            perror("writeBytesSerialPort");
            closeSerialPort();
            return -1;
        }

        if (bytes != FRAME_SIZE)
        {
            fprintf(stderr, "DISC frame was not completely sent.\n");
            closeSerialPort();
            return -1;
        }

        printf("DISC frame sent.\n");

        // Start timeout
        alarm(TIMEOUT);
        alarmEnabled = TRUE;

        enum state_machine state = OTHER;

        while (!frame_received && alarmEnabled)
        {
            // Read one byte from serial port
            // Check how many bytes were actually read by reading the return value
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

            if (processControlFrameByte(&state, byte, A_RX, UA))
            {
                printf("UA frame received.\n");
                frame_received = TRUE;
            }
        }

        alarm(0);
        alarmEnabled = FALSE;
    }

    if (frame_received)
    {
        printf("Closing serial port.\n");

        if (closeSerialPort() < 0)
        {
            perror("closeSerialPort");
            return -1;
        }

        printf("Connection closed.\n");

        return 0;
    }

    printf("Disconnection failed: maximum retries waiting for UA reached.\n");

    if (closeSerialPort() < 0)
    {
        perror("closeSerialPort");
        return -1;
    }

    return -1;
}

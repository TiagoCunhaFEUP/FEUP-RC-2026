// RCOM 2026/2027
//
// Application layer protocol implementation
#define _POSIX_C_SOURCE 200809L
#include "application_layer.h"
#include "link_layer.h"
#include "macros.h"
#include "statistics.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
/**
 * Build a START control packet containing the file size, file type and filename.
 *
 * @param filename Name of the file.
 * @param fileSize Size of the file in bytes.
 * @param packetSize Pointer to store the resulting packet size.
 * @return Pointer to the allocated control packet, or NULL on error.
 */
static unsigned char* buildControlPacket(const char* filename, long fileSize, int* packetSize)
{
    // Nr of bytes to represent the file size
    int sizeBytes = 0;
    long tempSize = fileSize;

    do
    {
        sizeBytes++;
        tempSize >>= 8;
    }
    while (tempSize > 0);

    // Filename length
    int filenameSize = strlen(filename);

    if (filenameSize > 255)
    {
        printf("Application Layer: Filename is too long.\n");
        return NULL;
    }

    // File extension
    const char* extension = strrchr(filename, '.');

    if (extension == NULL || extension == filename)
    {
        printf("Application Layer: Filename has no extension.\n");
        return NULL;
    }

    extension++;

    int fileTypeSize = strlen(extension);

    if (fileTypeSize > 255)
    {
        printf("Application Layer: File type is too long.\n");
        return NULL;
    }

    // Calculate packet size
    *packetSize = 7 + sizeBytes + filenameSize + fileTypeSize;

    unsigned char* controlPacket = malloc(*packetSize);

    if (controlPacket == NULL)
    {
        printf("Application Layer: Failed to allocate control packet.\n");
        return NULL;
    }

    // START control field
    controlPacket[0] = START;

    // File size TLV
    controlPacket[1] = FILE_SIZE;
    controlPacket[2] = sizeBytes;

    for (int i = 0; i < sizeBytes; i++)
    {
        controlPacket[3 + i] = (fileSize >> (8 * i)) & 0xFF;
    }

    int index = 3 + sizeBytes;

    // File type TLV
    controlPacket[index] = FILE_TYPE;
    controlPacket[index + 1] = fileTypeSize;

    memcpy(controlPacket + index + 2, extension, fileTypeSize);

    index += 2 + fileTypeSize;

    // Filename TLV
    controlPacket[index] = FILE_NAME;
    controlPacket[index + 1] = filenameSize;

    memcpy(controlPacket + index + 2, filename, filenameSize);

    return controlPacket;
}

/**
 * Handle the transmission of a file through the link layer.
 *
 * Opens the transmitter connection, sends the START packet, divides the file
 * into DATA packets, sends the END packet and closes the connection.
 *
 * @param file File to transmit.
 * @param controlPacket START control packet containing file information.
 * @param packetSize Size of the control packet in bytes.
 * @param llParameters Link layer configuration parameters.
 */
static void sendFile(FILE* file, unsigned char* controlPacket, int packetSize, LinkLayer llParameters)
{
    // Open connection
    if (llOpenTx(llParameters) < 0)
    {
        printf("Application Layer: Failed to open transmitter connection.\n");
        free(controlPacket);
        fclose(file);
        return;
    }

    // Send START packet
    if (llSend(controlPacket, packetSize) < 0)
    {
        printf("Application Layer: Failed to send START packet.\n");
        free(controlPacket);
        fclose(file);
        llCloseTx();
        return;
    }

    printf("START control packet sent.\n");

    // Data packets
    int dataSize = MAX_PAYLOAD_SIZE - 3;
    unsigned char dataPacket[MAX_PAYLOAD_SIZE];

    size_t bytesRead;

    // Build and send DATA packets
    while ((bytesRead = fread(dataPacket + 3, 1, dataSize, file)) > 0)
    {
        dataPacket[0] = DATA;
        dataPacket[1] = (bytesRead >> 8) & 0xFF;
        dataPacket[2] = bytesRead & 0xFF;

        if (llSend(dataPacket, bytesRead + 3) < 0)
        {
            printf("Application Layer: Failed to send DATA packet.\n");
            free(controlPacket);
            fclose(file);
            llCloseTx();
            return;
        }
    }

    if (ferror(file))
    {
        perror("Application Layer: Failed to read input file");
        free(controlPacket);
        fclose(file);
        llCloseTx();
        return;
    }

    printf("File data sent successfully.\n");

    if (fclose(file) != 0)
    {
        perror("Application Layer: Failed to close input file");
        free(controlPacket);
        llCloseTx();
        return;
    }

    // Turn built START control packet into END control packet
    controlPacket[0] = END;

    // Send END packet
    if (llSend(controlPacket, packetSize) < 0)
    {
        printf("Application Layer: Failed to send END packet.\n");
        free(controlPacket);
        llCloseTx();
        return;
    }

    printf("END control packet sent.\n");

    free(controlPacket);

    // Close connection
    if (llCloseTx() < 0)
    {
        printf("Application Layer: Failed to close transmitter connection.\n");
        return;
    }

    printf("Transmission completed successfully.\n");
}

/**
 * Receive and parse the START control packet.
 *
 * Extracts the file size, filename and file type, and stores a copy of the
 * START packet for comparison with the END packet.
 *
 * @param packet Buffer containing the received packet.
 * @param startPacket Buffer to store a copy of the START packet.
 * @param startPacketSize Pointer to store the START packet size.
 * @param receivedFileSize Pointer to store the expected file size.
 * @param receivedFilename Buffer to store the received filename.
 * @param receivedFileType Buffer to store the received file type.
 * @return 0 on success or -1 on error.
 */
static int receiveStartPacket(unsigned char* packet, unsigned char* startPacket,
                              int* startPacketSize, long* receivedFileSize,
                              char* receivedFilename, char* receivedFileType)
{
    int packetSize = llReceive(packet);

    if (packetSize < 0)
    {
        printf("Application Layer: Failed to receive START packet.\n");
        return -1;
    }

    // Check that this is a START packet
    if (packetSize < 1 || packet[0] != START)
    {
        printf("Application Layer: Expected a START packet.\n");
        return -1;
    }

    printf("START control packet received.\n");

    // Save START so we can compare it with END later
    memcpy(startPacket, packet, packetSize);
    *startPacketSize = packetSize;

    *receivedFileSize = -1;

    int fileSizeFound = FALSE;
    int filenameFound = FALSE;
    int fileTypeFound = FALSE;

    int index = 1;

    while (index < packetSize)
    {
        if (index + 2 > packetSize)
        {
            printf("Application Layer: Invalid START packet.\n");
            return -1;
        }

        unsigned char type = packet[index];
        unsigned char length = packet[index + 1];

        index += 2;

        if (index + length > packetSize)
        {
            printf("Application Layer: Invalid START packet.\n");
            return -1;
        }

        if (type == FILE_SIZE)
        {
            *receivedFileSize = 0;

            for (int i = 0; i < length; i++)
            {
                *receivedFileSize |=
                    (long)packet[index + i] << (8 * i);
            }

            fileSizeFound = TRUE;
        }
        else if (type == FILE_NAME)
        {
            if (length >= 256)
            {
                printf("Application Layer: Filename is too long.\n");
                return -1;
            }

            memcpy(receivedFilename, packet + index, length);
            receivedFilename[length] = '\0';
            filenameFound = TRUE;
        }
        else if (type == FILE_TYPE)
        {
            if (length >= 256)
            {
                printf("Application Layer: File type is too long.\n");
                return -1;
            }

            memcpy(receivedFileType, packet + index, length);
            receivedFileType[length] = '\0';
            fileTypeFound = TRUE;
        }

        index += length;
    }

    if (!fileSizeFound || !fileTypeFound || !filenameFound)
    {
        printf("Application Layer: START packet is missing required parameters.\n");
        return -1;
    }

    printf("Received filename: %s\n", receivedFilename);
    printf("Expected file size: %ld bytes\n", *receivedFileSize);
    printf("Received file type: %s\n", receivedFileType);

    return 0;
}

/**
 * Receive and process DATA packets until the END packet is received.
 *
 * Writes the received file data to the output file and verifies that the
 * total number of received bytes matches the expected file size.
 *
 * @param packet Buffer containing received packets.
 * @param startPacket Original START packet for comparison with END.
 * @param startPacketSize Size of the original START packet.
 * @param outputFile File where received data will be written.
 * @param receivedFileSize Expected total file size.
 * @param totalBytesReceived Pointer to store the total number of received bytes.
 * @return 0 on success or -1 on error.
 */
static int receiveFileData(unsigned char* packet, const unsigned char* startPacket,
                           int startPacketSize, FILE* outputFile,
                           long receivedFileSize, long* totalBytesReceived)
{
    int bytesReceived;
    *totalBytesReceived = 0;

    // Receive DATA packets until END packet
    while (1)
    {
        bytesReceived = llReceive(packet);

        if (bytesReceived < 0)
        {
            printf("Application Layer: Failed to receive packet.\n");
            return -1;
        }

        if (bytesReceived == 0)
        {
            printf("Application Layer: Received an empty packet.\n");
            return -1;
        }

        if (packet[0] == END)
        {
            if (bytesReceived != startPacketSize ||
                memcmp(packet + 1, startPacket + 1, startPacketSize - 1) != 0)
            {
                printf("END packet does not match START packet.\n");
                return -1;
            }

            printf("END control packet received.\n");
            break;
        }

        if (packet[0] != DATA)
        {
            printf("Application Layer: Unexpected packet type.\n");
            return -1;
        }

        if (bytesReceived < 3)
        {
            printf("Application Layer: Invalid DATA packet header.\n");
            return -1;
        }

        int dataLength = (packet[1] << 8) | packet[2];

        if (dataLength != bytesReceived - 3)
        {
            printf("Application Layer: Invalid DATA packet length.\n");
            return -1;
        }

        size_t bytesWritten = fwrite(packet + 3, 1, dataLength, outputFile);

        if (bytesWritten != (size_t)dataLength)
        {
            perror("Application Layer: Failed to write file data");
            return -1;
        }

        *totalBytesReceived += bytesWritten;
    }

    // Verify the total received file size
    if (*totalBytesReceived != receivedFileSize)
    {
        printf("Application Layer: File size mismatch.\n");
        printf("Expected: %ld bytes\n", receivedFileSize);
        printf("Received: %ld bytes\n", *totalBytesReceived);
        return -1;
    }

    return 0;
}

void applicationLayer(const char* serialPort, const char* role, int baudRate,
                      int nTries, int timeout, const char* filename)
{
    if (serialPort == NULL || role == NULL || filename == NULL)
    {
        printf("Application Layer: Invalid NULL argument.\n");
        return;
    }
    LinkLayer llParameters = {
        .baudRate = baudRate,
        .nRetransmissions = nTries,
        .timeout = timeout,
    };

    if (strlen(serialPort) >= sizeof(llParameters.serialPort))
    {
        printf("Application Layer: Serial port path is too long.\n");
        return;
    }

    strcpy(llParameters.serialPort, serialPort);

    FILE* file = NULL;
    long fileSize = 0;
    unsigned char* controlPacket = NULL;
    int packetSize = 0;

    // STATS

    stats.role = role;
    stats.baudRate = llParameters.baudRate;

    if (strcmp(role, "tx") == 0)
    {
        file = fopen(filename, "rb");

        if (file == NULL)
        {
            perror("Application Layer: Failed to open input file");
            return;
        }

        if (fseek(file, 0, SEEK_END) != 0)
        {
            perror("Application Layer: Failed to seek to end of file");
            fclose(file);
            return;
        }

        fileSize = ftell(file);

        if (fileSize < 0)
        {
            perror("Application Layer: Failed to determine file size");
            fclose(file);
            return;
        }

        rewind(file);

        printf("\nFile: %s\n", filename);
        printf("File size: %ld bytes\n", fileSize);

        // Build START control packet
        controlPacket = buildControlPacket(filename, fileSize, &packetSize);

        if (controlPacket == NULL)
        {
            fclose(file);
            return;
        }
    }

    if (strcmp(role, "tx") == 0)
    {
        sendFile(file, controlPacket, packetSize, llParameters);
    }
    else if (strcmp(role, "rx") == 0)
    {
        // Open connection
        if (llOpenRx(llParameters) < 0)
        {
            printf("Application Layer: Failed to open receiver connection.\n");
            return;
        }

        unsigned char packet[MAX_PAYLOAD_SIZE + 1]; // + 1 for bcc2
        unsigned char startPacket[MAX_PAYLOAD_SIZE + 1];

        int startPacketSize = 0;

        long receivedFileSize = -1;
        char receivedFilename[256] = {0};
        char receivedFileType[256] = {0};

        clock_gettime(CLOCK_MONOTONIC, &stats.startTime);

        if (receiveStartPacket(packet, startPacket,
                               &startPacketSize, &receivedFileSize,
                               receivedFilename, receivedFileType) < 0)
        {
            llCloseRx();
            return;
        }

        // Output file
        FILE* outputFile = fopen(filename, "wb");

        if (outputFile == NULL)
        {
            perror("Application Layer: Failed to open output file");
            llCloseRx();
            return;
        }

        long totalBytesReceived = 0;

        if (receiveFileData(packet, startPacket,
                            startPacketSize, outputFile,
                            receivedFileSize, &totalBytesReceived) < 0)
        {
            fclose(outputFile);
            llCloseRx();
            return;
        }

        clock_gettime(CLOCK_MONOTONIC, &stats.endTime);

        if (fclose(outputFile) != 0)
        {
            perror("Application Layer: Failed to close output file");
            llCloseRx();
            return;
        }

        if (llCloseRx() < 0)
        {
            printf("Application Layer: Failed to close receiver connection.\n");
            return;
        }

        printf("File received successfully!\n");
        printf("Filename: %s\n", filename);
        printf("Size: %ld bytes\n", totalBytesReceived);
    }
    else
    {
        printf("Invalid role: %s. Must be 'tx' or 'rx'.\n", role);
    }

    print_statistics(&stats);
}

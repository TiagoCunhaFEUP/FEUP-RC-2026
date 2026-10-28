// RCOM 2026/2027
//
// Application layer protocol implementation

#include "application_layer.h"
#include "link_layer.h"
#include "macros.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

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

        // START control packet
        int sizeBytes = 0;
        long tempSize = fileSize;

        do
        {
            sizeBytes++;
            tempSize >>= 8;
        }
        while (tempSize > 0);

        int filenameSize = strlen(filename);

        if (filenameSize > 255)
        {
            printf("Application Layer: Filename is too long.\n");
            fclose(file);
            return;
        }

        const char* extension = strrchr(filename, '.');

        if (extension == NULL || extension == filename)
        {
            printf("Application Layer: Filename has no extension.\n");
            fclose(file);
            return;
        }

        extension++;

        int fileTypeSize = strlen(extension);

        if (fileTypeSize > 255)
        {
            printf("Application Layer: File type is too long.\n");
            fclose(file);
            return;
        }

        packetSize = 7 + sizeBytes + filenameSize + fileTypeSize;

        controlPacket = malloc(packetSize);

        if (controlPacket == NULL)
        {
            printf("Application Layer: Failed to allocate control packet.\n");
            fclose(file);
            return;
        }

        controlPacket[0] = START;

        // File size
        controlPacket[1] = FILE_SIZE;
        controlPacket[2] = sizeBytes;

        for (int i = 0; i < sizeBytes; i++)
        {
            controlPacket[3 + i] = (fileSize >> (8 * i)) & 0xFF;
        }

        int index = 3 + sizeBytes;

        // File type
        controlPacket[index] = FILE_TYPE;
        controlPacket[index + 1] = fileTypeSize;

        memcpy(controlPacket + index + 2, extension, fileTypeSize);

        index += 2 + fileTypeSize;

        // File name
        controlPacket[index] = FILE_NAME;
        controlPacket[index + 1] = filenameSize;

        memcpy(controlPacket + index + 2, filename, filenameSize);
    }

    if (strcmp(role, "tx") == 0)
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
        int dataSize = MAX_PAYLOAD_SIZE - 3; // 997 bytes + 3 bytes for control field, L2 and L1
        unsigned char dataPacket[MAX_PAYLOAD_SIZE];

        size_t bytesRead;

        // Build data packets
        while ((bytesRead = fread(dataPacket + 3, 1, dataSize, file)) > 0)
        {
            dataPacket[0] = DATA;
            dataPacket[1] = (bytesRead >> 8) & 0xFF;
            dataPacket[2] = bytesRead & 0xFF;
            // Send data packet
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

        file = NULL;

        // END control packet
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
        controlPacket = NULL;

        // Close connection
        if (llCloseTx() < 0)
        {
            printf("Application Layer: Failed to close transmitter connection.\n");
            return;
        }

        printf("Transmission completed successfully.\n");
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

        int packetSize = llReceive(packet);

        if (packetSize < 0)
        {
            printf("Application Layer: Failed to receive START packet.\n");
            llCloseRx();
            return;
        }

        // Receive START control packet
        if (packetSize < 1 || packet[0] != START)
        {
            printf("Application Layer: Expected a START packet.\n");
            llCloseRx();
            return;
        }

        printf("START control packet received.\n");

        // Save START so we can compare it with END later
        unsigned char startPacket[MAX_PAYLOAD_SIZE + 1];
        memcpy(startPacket, packet, packetSize);
        int startPacketSize = packetSize;

        long receivedFileSize = -1;
        char receivedFilename[256] = {0};
        char receivedFileType[256] = {0};

        int fileSizeFound = FALSE;
        int filenameFound = FALSE;
        int fileTypeFound = FALSE;

        int index = 1;

        while (index < packetSize)
        {
            if (index + 2 > packetSize)
            {
                printf("Application Layer: Invalid START packet.\n");
                llCloseRx();
                return;
            }

            unsigned char type = packet[index];
            unsigned char length = packet[index + 1];

            index += 2;

            if (index + length > packetSize)
            {
                printf("Application Layer: Invalid START packet.\n");
                llCloseRx();
                return;
            }

            if (type == FILE_SIZE)
            {
                receivedFileSize = 0;

                for (int i = 0; i < length; i++)
                {
                    receivedFileSize |= (long)packet[index + i] << (8 * i);
                }
                fileSizeFound = TRUE;
            }
            else if (type == FILE_NAME)
            {
                if (length >= sizeof(receivedFilename))
                {
                    printf("Application Layer: Filename is too long.\n");
                    llCloseRx();
                    return;
                }

                memcpy(receivedFilename, packet + index, length);
                receivedFilename[length] = '\0';
                filenameFound = TRUE;
            }
            else if (type == FILE_TYPE)
            {
                if (length >= sizeof(receivedFileType))
                {
                    printf("Application Layer: File type is too long.\n");
                    llCloseRx();
                    return;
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
            llCloseRx();
            return;
        }

        printf("Received filename: %s\n", receivedFilename);
        printf("Expected file size: %ld bytes\n", receivedFileSize);
        printf("Received file type: %s\n", receivedFileType);

        // Output file
        char outputFilename[512];

        const char* extension = strrchr(receivedFilename, '.');

        if (extension != NULL && extension != receivedFilename)
        {
            size_t nameLength = extension - receivedFilename;

            snprintf(outputFilename, sizeof(outputFilename),
                     "%.*s-received%s",
                     (int)nameLength, receivedFilename, extension);
        }
        else
        {
            snprintf(outputFilename, sizeof(outputFilename),
                     "%s-received", receivedFilename);
        }

        FILE* outputFile = fopen(outputFilename, "wb");

        if (outputFile == NULL)
        {
            perror("Application Layer: Failed to open output file");
            llCloseRx();
            return;
        }

        int bytesReceived;
        long totalBytesReceived = 0;

        // Received DATA packets until END packet
        while (1)
        {
            bytesReceived = llReceive(packet);

            if (bytesReceived < 0)
            {
                printf("Application Layer: Failed to receive packet.\n");
                fclose(outputFile);
                llCloseRx();
                return;
            }

            if (bytesReceived == 0)
            {
                printf("Application Layer: Received an empty packet.\n");
                fclose(outputFile);
                llCloseRx();
                return;
            }

            if (packet[0] == END)
            {
                if (bytesReceived != startPacketSize ||
                    memcmp(packet + 1, startPacket + 1, startPacketSize - 1) != 0)
                {
                    printf("END packet does not match START packet.\n");
                    fclose(outputFile);
                    llCloseRx();
                    return;
                }
                printf("END control packet received.\n");
                break;
            }

            if (packet[0] != DATA)
            {
                printf("Application Layer: Unexpected packet type.\n");
                fclose(outputFile);
                llCloseRx();
                return;
            }

            if (bytesReceived < 3)
            {
                printf("Application Layer: Invalid DATA packet header.\n");
                fclose(outputFile);
                llCloseRx();
                return;
            }

            int dataLength = (packet[1] << 8) | packet[2];

            if (dataLength != bytesReceived - 3)
            {
                printf("Application Layer: Invalid DATA packet length.\n");
                fclose(outputFile);
                llCloseRx();
                return;
            }

            size_t bytesWritten = fwrite(packet + 3, 1, dataLength, outputFile);

            if (bytesWritten != (size_t)dataLength)
            {
                perror("Application Layer: Failed to write file data");
                fclose(outputFile);
                llCloseRx();
                return;
            }

            totalBytesReceived += bytesWritten;
        }

        if (totalBytesReceived != receivedFileSize)
        {
            printf("Application Layer: File size mismatch.\n");
            printf("Expected: %ld bytes\n", receivedFileSize);
            printf("Received: %ld bytes\n", totalBytesReceived);

            fclose(outputFile);
            llCloseRx();
            return;
        }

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
        printf("Filename: %s\n", outputFilename);
        printf("Size: %ld bytes\n", totalBytesReceived);
    }
    else
    {
        printf("Invalid role: %s. Must be 'tx' or 'rx'.\n", role);
    }
}

// RCOM 2026/2027
//
// Application layer protocol implementation

#include "application_layer.h"
#include "link_layer.h"

#include <stdio.h>
#include <string.h>

void applicationLayer(const char *serialPort, const char *role, int baudRate,
                      int nTries, int timeout, const char *filename)
{
    // ----------------------------------------------------
    // TODO: Adapt and extend this code according to the specifications of the project.
    // ----------------------------------------------------

    LinkLayer llParameters = {
        .baudRate = baudRate,
        .nRetransmissions = nTries,
        .timeout = timeout,
    };
    strcpy(llParameters.serialPort, serialPort);

    if (strcmp(role, "tx") == 0)
    {
        if (llOpenTx(llParameters) < 0)
            return;

        unsigned char testData[] = {0x41, 0x7E, 0x43};

        llSend(testData, sizeof(testData));
    }
    else if (strcmp(role, "rx") == 0)
    {
        if (llOpenRx(llParameters) < 0)
            return;;

        unsigned char finalData[MAX_PAYLOAD_SIZE];

        int receivedSize = llReceive(finalData);

        if (receivedSize < 0)
        {
            printf("Failed to receive I-frame.\n");
            return;
        }

        printf("Received %d bytes of data.\n", receivedSize);
        for (int i = 0; i < receivedSize; i++)
            printf("%02x\n", finalData[i]);
    }
    else
    {
        printf("Invalid role: %s. Must be 'tx' or 'rx'.\n", role);
        return;
    }
}

// RCOM 2026/2027
//
// Application layer protocol implementation

#include "application_layer.h"
#include "link_layer.h"

#include <stdio.h>
#include <string.h>
#include "macros.h"

int end_packet_received = FALSE;
// FILE *output_file;
unsigned char packet[MAX_PAYLOAD_SIZE];

void parse_start_packet(const unsigned char *packet, int packet_size) {
    // PRIMEIRO BYTE -> IDENTIFICA O PACOTE
    // SEGUNDO BYTE -> IDENTIFICA O TIPO DE PARÂMETRO
    // TERCEIRO BYTE -> COMPRIMENTO DO CAMPO 4
    // QUARTO BYTE -> CAMPO 4
    // REPETE
    unsigned char type = packet[1]; // T
    unsigned char length = packet[2]; // L
    
    if (!length) { // size
        
    } else { // name

    }
}

void parse_data_packet(const unsigned char *packet, int packet_size) {
    // PRIMEIRO BYTE -> IDENTIFICA O PACOTE
    // SEGUNDO E TERCEIRO BYTE -> TAMANHO DO PAYLOAD EM BYTES
    // RESTANTES -> PAYLOAD

}

void parse_end_packet(const unsigned char *packet, int packet_size) {
    
}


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
            return;
    
            // conection OK

        while (!end_packet_received) { 
            
            int chars_read = llReceive(packet); 
            
            if ( chars_read < 0) {
                printf("Application_layer: Something went wrong with I frame payload.\n");
                return;
            }

            switch (packet[0]) {
                case START:
                    printf("START packet received.\n");
                    parse_start_packet(packet, chars_read);
                    break;
                case DATA:
                    printf("DATA packet received.\n");
                    parse_data_packet(packet, chars_read);
                    break;
                case END:
                    printf("END packet received.\n");
                    parse_end_packet(packet, chars_read);
                    break;
                default:
                    printf("Application layer: array is not a known packet.\n");
                    // fazer alguma coisa (?)
                    break;
            }
        }
    }
    else
    {
        printf("Invalid role: %s. Must be 'tx' or 'rx'.\n", role);
        return;
    }
}



/* USADO PARA TESTE
        unsigned char finalData[MAX_PAYLOAD_SIZE];

        int receivedSize = llReceive(finalData);

        if (receivedSize < 0)
        {
            printf("Failed to receive I-frame.\n");
            return;
        }

        printf("Received %d bytes of data.\n", receivedSize);
        for (int i = 0; i < receivedSize; i++)
            printf("%02x\n", finalData[i]); */


            /*
            if packet==control packet (START)  
                » extract name and size of the file to be received 
                » create file for writing/appending 
            » else if packet== data packet 
                » parse packet and extract fragment of data 
                » write/append data segment in disk file 
            » Invoke llclose
            */

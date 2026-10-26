// RCOM 2026/2027
//
// Application layer protocol implementation

#include "application_layer.h"


int end_packet_received = FALSE;
FILE *output_file;
__uint64_t file_size;
unsigned char packet[MAX_PAYLOAD_SIZE];
char file_name[256];

int parse_start_packet(const unsigned char *packet, int packet_size) {
    // PRIMEIRO BYTE -> IDENTIFICA O PACOTE
    // SEGUNDO BYTE -> IDENTIFICA O TIPO DE PARÂMETRO
    // TERCEIRO BYTE -> COMPRIMENTO DO CAMPO 4
    // QUARTO BYTE -> CAMPO 4
    // REPETE

    if (packet == NULL || packet_size < 3) {
        return -1;
    }
    int index = 1; // Ignore C

    int received_size = FALSE;
    int received_name = FALSE;

    uint64_t parsed_size = 0;
    char parsed_name[256];     

    // int size_parsed = FALSE;
    // int name_parsed = FALSE;

    while (index < packet_size) {

        if (packet_size - index < 2) {
            printf("Application Layer: Invalid TLV header.\n");
            return -1;
        }
        
        unsigned char type = packet[index++]; // T
        unsigned char length = packet[index++]; // L

         if (length > packet_size - index) {
            printf("Application Layer: Invalid START packet.\n");
            return -1;
        }

        if (type == 0) { // size
            
            if (received_size || length == 0 || length > 8) {
                printf("Invalid file size length.\n");
                return -1;
            }

            /* if (name_parsed) {
                 printf("Name of the file is already parsed, but the size is not.\n");
                 return -1;
            }*/

            parsed_size = 0;

            
            for (unsigned char i = 0; i < length; i++) {
                parsed_size = parsed_size << 8 | packet[index + i];
            }
            received_size = TRUE;
        
        } else if (type == 1) { // name
            
            if (received_name || length == 0) {
                printf("Application Layer: Invalid file name.\n");
                return -1;
            }
            
            // verificar se o nome do ficheiro não contém nenhum '\0'

            if (memchr(packet + index, '\0', length) != NULL) {
                printf("Application Layer: Invalid file name.\n");
                return -1;
            } 

            for (int i = 0; i < length; i++) {
                parsed_name[i] = packet[index + i];
            }
            parsed_name[length] = '\0';
            received_name = TRUE;

        } else {
            printf("Application Layer: Unknown TLV type.\n");
            return -1;
        }
        index += length;
        
    }

    if (!received_size || !received_name) {
        printf("Application Layer: Missing START parameters.\n");
        return -1;
    }

    if (output_file != NULL) {
        printf("Application Layer: Output file already open.\n");
        return -1;
    }

    output_file = fopen(parsed_name, "wb");
    if (output_file == NULL) {
        printf("The file is not open.\n");
        return -1;
    }

    file_size = parsed_size;
    strcpy(file_name, parsed_name);
    return 0;
}

int parse_data_packet(const unsigned char *packet, int packet_size, FILE* output_file) {
    // PRIMEIRO BYTE -> IDENTIFICA O PACOTE
    // SEGUNDO E TERCEIRO BYTE -> TAMANHO DO PAYLOAD EM BYTES
    // RESTANTES -> PAYLOAD
    if (packet == NULL || packet_size < 3) {
        return -1;
    }
    int index = 1;
    unsigned char l2 = packet[index++];
    unsigned char l1 = packet[index++];

    int data_size_parsed = 256 * l2 + l1; 

    if (data_size_parsed != packet_size - 3) {
        
        printf("Application Layer: Invalid DATA packet.\n");
        return -1;
    
    }

    if (data_size_parsed <= 0) {printf("No data");return -1;}
    
    if (output_file != NULL) {

        if (fwrite(packet + 3,1,data_size_parsed, output_file) < data_size_parsed) {
            
            // bytes written to output file are less than data size
            
            printf("Application Layer: Error during file writing.\n");
            return -1;

        }

    }
    
    
    return 0;
}

int parse_end_packet(const unsigned char *packet, int packet_size) {
    
    if (packet == NULL || packet_size < 3) {
        return -1;
    }
    int index = 1; // Ignore C

    int received_size = FALSE;
    int received_name = FALSE;

    uint64_t parsed_size = 0;
    char parsed_name[256];     

    while (index < packet_size) {

        if (packet_size - index < 2) {
            printf("Application Layer: Invalid TLV header.\n");
            return -1;
        }
        
        unsigned char type = packet[index++]; // T
        unsigned char length = packet[index++]; // L

         if (length > packet_size - index) {
            printf("Application Layer: Invalid END packet.\n");
            return -1;
        }

        if (type == 0) { // size
            
            if (received_size || length == 0 || length > 8) {
                printf("Invalid file size length.\n");
                return -1;
            }

            parsed_size = 0;

            
            for (unsigned char i = 0; i < length; i++) {
                parsed_size = parsed_size << 8 | packet[index + i];
            }
            received_size = TRUE;
        
        } else if (type == 1) { // name
            
            if (received_name || length == 0) {
                printf("Application Layer: Invalid file name.\n");
                return -1;
            }

           // verificar se o nome do ficheiro não contém nenhum '\0'

            if (memchr(packet + index, '\0', length) != NULL) {
                printf("Application Layer: Invalid file name.\n");
                return -1;
            } 

            for (int i = 0; i < length; i++) {
                parsed_name[i] = packet[index + i];
            }
            parsed_name[length] = '\0';
            received_name = TRUE;

        } else {
            printf("Application Layer: Unknown TLV type.\n");
            return -1;
        }
        index += length;
        
    }

    if (!received_size || !received_name) {
        printf("Application Layer: Missing END parameters.\n");
        return -1;
    }

    
    if (output_file == NULL) {
        printf("Application Layer: No output file is open.\n");
        return -1;
    }


    if (file_size != parsed_size || strcmp(file_name, parsed_name) != 0) {
        
        printf("Application Layer: END does not match START.\n");
        return -1;

    }
    
    if (fclose(output_file) != 0) {
        output_file = NULL;
        perror("Application Layer: fclose");
        return -1;
    }

    output_file = NULL;
    end_packet_received = TRUE;

return 0;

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
        if (llOpenRx(llParameters) < 0)  {

            printf("Application Layer: Failed to open connection.\n");
            return;
        }
            
    
            // conection OK
        
        int start_packet_parsed = FALSE;
        

        while (!end_packet_received) { 
            
            int chars_read = llReceive(packet); 
            
            if ( chars_read <= 0) {
                printf("Application_layer: Something went wrong with I frame payload.\n");
                break;
            }

            switch (packet[0]) {
                case START:
                    if (start_packet_parsed) {
                        printf("Application Layer: start packet was already parsed.\n");
                        break;
                    }
                    
                    if (parse_start_packet(packet, chars_read) < 0) {
                        printf("Application Layer: Error in START packet parsing.\n");
                        break;
                    }
                    // printf("START packet parsed.\n");
                    start_packet_parsed = TRUE;
                    break;
                case DATA:
                    if (!start_packet_parsed) {
                        printf("Application Layer: DATA packet parsing before START packet parsing.\n");
                        break;
                    }
                    printf("DATA packet received.\n");
                    if (parse_data_packet(packet, chars_read, output_file) < 0) {
                        printf("Application Layer: Error in DATA packet parsing.\n");
                        break;
                    }

                    // data_packet_parsed = TRUE;
                    break;
                case END:
                    printf("END packet received.\n");
                    if (parse_end_packet(packet, chars_read) < 0) {
                        printf("Application Layer: Error in END packet parsing.\n");
                        break;
                    }
                    break;
                default:
                    printf("Application layer: array is not a known packet.\n");
                    break;
            }

        }

        if (output_file != NULL) {
            fclose(output_file);
            output_file = NULL;
        }


        // Provisório, esperar pela implementação de llCloseRx();
        printf("Transfer is done.\n");

        printf("File name: %s", file_name);

        printf("File size: %lu", file_size);

        printf("Closing connection...\n");
        
        llCloseRx();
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

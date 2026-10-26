// RCOM 2026/2027
//
// Application layer protocol header.
// DO NOT CHANGE THIS FILE

#ifndef APPLICATION_LAYER_H
#define APPLICATION_LAYER_H

#include "link_layer.h"
#include "macros.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>


/**
 * Application layer main function.
 *
 * @param serialPort: Serial port name (e.g., /dev/ttyS0 or /tmp/ttyS10).
 * @param role: Application role {"tx", "rx"}.
 * @param baudrate: Baudrate of the serial port.
 * @param nTries: Maximum number of frame retries.
 * @param timeout: Frame timeout.
 * @param filename: Name of the file to send / receive.
 * @return 0 on success or -1 on error.
 */
void applicationLayer(const char *serialPort, const char *role, int baudRate,
                      int nTries, int timeout, const char *filename);

int parse_start_packet(const unsigned char *packet, int packet_size);
int parse_data_packet(const unsigned char *packet, int packet_size, FILE* output_file);
int parse_end_packet(const unsigned char *packet, int packet_size);

#endif // APPLICATION_LAYER_H

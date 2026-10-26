#include <assert.h>
#include <stdio.h>

#include "../src/application_layer.h"

void test_invalid_start(void) {
    unsigned char packet[] = {
        0x01,       // START
        0x00, 0x05, // File size: 5 bytes
        0x03, 0xE8  // But only 2 bytes are provided
    };

    assert(parse_start_packet(packet, sizeof(packet)) == -1);
}

int main(void) {
    test_invalid_start();

    printf("All tests passed!\n");
    return 0;
}
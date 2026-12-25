// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef WAVEX_DOOM_SERIAL_PROTO_H
#define WAVEX_DOOM_SERIAL_PROTO_H
#include <stdint.h>

#define DOOM_SERIAL_MAX_PAYLOAD 256
#define DOOM_SERIAL_HEADER_SIZE 16
#define DOOM_SERIAL_FRAME_MAX (DOOM_SERIAL_HEADER_SIZE + DOOM_SERIAL_MAX_PAYLOAD + 2)

enum {
    DOOM_SERIAL_REQUEST = 1,
    DOOM_SERIAL_DATA = 2,
    DOOM_SERIAL_ERROR = 3
};

typedef struct {
    uint8_t type;
    uint16_t request_id;
    uint8_t wad_id;
    uint32_t offset;
    uint16_t length;
    uint8_t payload[DOOM_SERIAL_MAX_PAYLOAD];
} doom_serial_frame_t;

typedef struct {
    uint8_t bytes[DOOM_SERIAL_FRAME_MAX];
    uint16_t used;
    uint16_t expected;
    uint32_t bad_frames;
} doom_serial_parser_t;

uint16_t doom_serial_crc16(const uint8_t *data, unsigned length);
void doom_serial_parser_init(doom_serial_parser_t *parser);
/* Feed one byte. Returns 1 for a complete valid frame, 0 otherwise. */
int doom_serial_parser_byte(doom_serial_parser_t *parser, uint8_t byte,
                            doom_serial_frame_t *frame);
/* Build a request frame. Returns encoded length, or 0 for invalid arguments. */
unsigned doom_serial_request_frame(uint8_t *out, unsigned capacity,
                                   uint16_t request_id, uint8_t wad_id,
                                   uint32_t offset, uint16_t length);
#endif

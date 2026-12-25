// SPDX-License-Identifier: GPL-3.0-or-later
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "doom_serial_proto.h"

static unsigned make_data(uint8_t *out, uint16_t id, uint8_t wad,
                          uint32_t offset, const uint8_t *data, uint16_t n)
{
    static const uint8_t magic[4] = { 'W', 'X', 'D', 'M' };
    memcpy(out, magic, 4);
    out[4] = 1; out[5] = DOOM_SERIAL_DATA;
    out[6] = (uint8_t)id; out[7] = (uint8_t)(id >> 8);
    out[8] = wad; out[9] = 0;
    out[10] = (uint8_t)offset; out[11] = (uint8_t)(offset >> 8);
    out[12] = (uint8_t)(offset >> 16); out[13] = (uint8_t)(offset >> 24);
    out[14] = (uint8_t)n; out[15] = (uint8_t)(n >> 8);
    memcpy(out + 16, data, n);
    uint16_t crc = doom_serial_crc16(out, 16u + n);
    out[16 + n] = (uint8_t)crc; out[17 + n] = (uint8_t)(crc >> 8);
    return 18u + n;
}

static int feed(doom_serial_parser_t *p, const uint8_t *bytes, unsigned n,
                doom_serial_frame_t *frame)
{
    int got = 0;
    for (unsigned i = 0; i < n; i++)
        if (doom_serial_parser_byte(p, bytes[i], frame)) got++;
    return got;
}

int main(void)
{
    static const uint8_t check[] = "123456789";
    assert(doom_serial_crc16(check, 9) == 0x29B1);

    doom_serial_parser_t parser;
    doom_serial_frame_t frame;
    uint8_t request[18];
    doom_serial_parser_init(&parser);
    assert(doom_serial_request_frame(request, sizeof request, 0x1234, 2,
                                     0x10203040u, 256) == sizeof request);
    assert(feed(&parser, request, 7, &frame) == 0);
    assert(feed(&parser, request + 7, sizeof request - 7, &frame) == 1);
    assert(frame.type == DOOM_SERIAL_REQUEST);
    assert(frame.request_id == 0x1234 && frame.wad_id == 2);
    assert(frame.offset == 0x10203040u && frame.length == 256);

    uint8_t payload[256], response[DOOM_SERIAL_FRAME_MAX];
    for (unsigned i = 0; i < sizeof payload; i++) payload[i] = (uint8_t)i;
    unsigned response_n = make_data(response, 77, 1, 512, payload, sizeof payload);
    doom_serial_parser_init(&parser);
    assert(feed(&parser, response, response_n, &frame) == 1);
    assert(frame.type == DOOM_SERIAL_DATA && frame.request_id == 77);
    assert(frame.offset == 512 && frame.length == 256);
    assert(memcmp(frame.payload, payload, sizeof payload) == 0);

    uint8_t corrupt[18];
    memcpy(corrupt, request, sizeof corrupt);
    corrupt[17] ^= 0x80;
    doom_serial_parser_init(&parser);
    assert(feed(&parser, corrupt, sizeof corrupt, &frame) == 0);
    assert(parser.bad_frames == 1);
    assert(feed(&parser, request, sizeof request, &frame) == 1);
    assert(frame.request_id == 0x1234);

    assert(doom_serial_request_frame(request, sizeof request, 1, 3, 0, 1) == 0);
    assert(doom_serial_request_frame(request, 17, 1, 1, 0, 1) == 0);
    puts("Doom serial protocol: OK");
    return 0;
}

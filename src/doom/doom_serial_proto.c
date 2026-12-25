// SPDX-License-Identifier: GPL-3.0-or-later
#include "doom_serial_proto.h"

static const uint8_t magic[4] = { 'W', 'X', 'D', 'M' };

uint16_t doom_serial_crc16(const uint8_t *data, unsigned length)
{
    uint16_t crc = 0xFFFFu;
    for (unsigned i = 0; i < length; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (unsigned b = 0; b < 8; b++)
            crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u)
                                  : (uint16_t)(crc << 1);
    }
    return crc;
}

void doom_serial_parser_init(doom_serial_parser_t *p)
{
    p->used = 0;
    p->expected = 0;
    p->bad_frames = 0;
}

static void parser_shift(doom_serial_parser_t *p)
{
    if (p->used) {
        for (unsigned i = 1; i < p->used; i++) p->bytes[i - 1] = p->bytes[i];
        p->used--;
    }
    p->expected = 0;
}

static void parser_sync(doom_serial_parser_t *p)
{
    while (p->used) {
        unsigned n = p->used < 4 ? p->used : 4;
        unsigned i;
        for (i = 0; i < n && p->bytes[i] == magic[i]; i++) {}
        if (i == n) return;
        parser_shift(p);
    }
}

int doom_serial_parser_byte(doom_serial_parser_t *p, uint8_t byte,
                            doom_serial_frame_t *frame)
{
    if (p->used >= DOOM_SERIAL_FRAME_MAX) {
        p->bad_frames++;
        parser_shift(p);
    }
    p->bytes[p->used++] = byte;
    parser_sync(p);
    if (p->used < DOOM_SERIAL_HEADER_SIZE) return 0;

    uint8_t type = p->bytes[5], wad_id = p->bytes[8];
    uint16_t length = (uint16_t)(p->bytes[14] | (uint16_t)p->bytes[15] << 8);
    if (p->bytes[4] != 1 || type < DOOM_SERIAL_REQUEST || type > DOOM_SERIAL_ERROR ||
        (wad_id != 1 && wad_id != 2) || p->bytes[9] != 0 ||
        length > DOOM_SERIAL_MAX_PAYLOAD ||
        (type == DOOM_SERIAL_REQUEST && length == 0) ||
        (type == DOOM_SERIAL_DATA && length == 0) ||
        (type == DOOM_SERIAL_ERROR && length != 0)) {
        p->bad_frames++;
        parser_shift(p);
        parser_sync(p);
        return 0;
    }

    unsigned payload_n = type == DOOM_SERIAL_REQUEST || type == DOOM_SERIAL_ERROR ? 0u : length;
    p->expected = (uint16_t)(DOOM_SERIAL_HEADER_SIZE + payload_n + 2u);
    if (p->used < p->expected) return 0;

    uint16_t got = (uint16_t)(p->bytes[p->expected - 2] |
                              (uint16_t)p->bytes[p->expected - 1] << 8);
    uint16_t want = doom_serial_crc16(p->bytes, p->expected - 2);
    if (got != want) {
        p->bad_frames++;
        parser_shift(p);
        parser_sync(p);
        return 0;
    }

    frame->type = type;
    frame->request_id = (uint16_t)(p->bytes[6] | (uint16_t)p->bytes[7] << 8);
    frame->wad_id = wad_id;
    frame->offset = (uint32_t)p->bytes[10] |
                    (uint32_t)p->bytes[11] << 8 |
                    (uint32_t)p->bytes[12] << 16 |
                    (uint32_t)p->bytes[13] << 24;
    frame->length = length;
    for (unsigned i = 0; i < payload_n; i++) frame->payload[i] = p->bytes[16 + i];
    p->used = 0;
    p->expected = 0;
    return 1;
}

unsigned doom_serial_request_frame(uint8_t *out, unsigned capacity,
                                   uint16_t request_id, uint8_t wad_id,
                                   uint32_t offset, uint16_t length)
{
    if (!out || capacity < DOOM_SERIAL_HEADER_SIZE + 2u ||
        (wad_id != 1 && wad_id != 2) || length == 0 ||
        length > DOOM_SERIAL_MAX_PAYLOAD) return 0;

    for (unsigned i = 0; i < 4; i++) out[i] = magic[i];
    out[4] = 1;
    out[5] = DOOM_SERIAL_REQUEST;
    out[6] = (uint8_t)request_id;
    out[7] = (uint8_t)(request_id >> 8);
    out[8] = wad_id;
    out[9] = 0;
    out[10] = (uint8_t)offset;
    out[11] = (uint8_t)(offset >> 8);
    out[12] = (uint8_t)(offset >> 16);
    out[13] = (uint8_t)(offset >> 24);
    out[14] = (uint8_t)length;
    out[15] = (uint8_t)(length >> 8);
    uint16_t crc = doom_serial_crc16(out, DOOM_SERIAL_HEADER_SIZE);
    out[16] = (uint8_t)crc;
    out[17] = (uint8_t)(crc >> 8);
    return DOOM_SERIAL_HEADER_SIZE + 2u;
}

/* Packets: what the GPU is given to draw. Their structures are in library.h (struct poly_ft4 and the others).
 *
 * The library has functions for what is done here, too, but the game mostly does it by itself; and a call of the library is one
 * that others can see. So these stand for the rest.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKSF_PACKETS_H
#define MKSF_PACKETS_H

#include "picture_buffers.h"

enum {                                                  /* what a packet is: its `code` */
    POLY_F3 = 0x20, POLY_FT3 = 0x24, POLY_G3 = 0x30, POLY_GT3 = 0x34,
    POLY_F4 = 0x28, POLY_FT4 = 0x2C, POLY_G4 = 0x38, POLY_GT4 = 0x3C,
    LINE_F2 = 0x40, LINE_F3 = 0x48, LINE_G2 = 0x50, TILE = 0x60, SPRITE = 0x64,
    TRANSLUCENT = 0x02                                  /* is added to one of those */
};

/* Room for the next one in the picture that is made now */
static inline void *packet_new(void) {
    struct picture *picture = AT(struct picture, g_picture);
    void *packet = port_at(picture->next_packet);
    picture->next_packet += PACKET_BYTES;
    return packet;
}

/* What it is, and with that how many words follow the link. The link itself stays as it is until the packet is hung in. */
#define PACKET_BEGIN(packet, kind) \
    (((uint8_t *)&(packet)->tag)[3] = sizeof *(packet) / 4 - 1, (packet)->code = (uint8_t)(kind))

/* The corners of a POLY_...4 that is a rectangle: in rows, from left to right */
#define PACKET_RECTANGLE(packet, left, top, right, bottom)                  \
    ((packet)->x0 = (packet)->x2 = (int16_t)(left),                         \
     (packet)->x1 = (packet)->x3 = (int16_t)(right),                        \
     (packet)->y0 = (packet)->y1 = (int16_t)(top),                          \
     (packet)->y2 = (packet)->y3 = (int16_t)(bottom))

/* An entry of that picture's ordering table: 0 lies on top, and what has a higher number is farther back. */
static inline uint32_t *order_entry(int32_t depth) { return AT(uint32_t, AT(struct picture, g_picture)->order) + depth; }

/* Hangs it into a chain, before all that is there already: so it is drawn first, and the others over it. */
static inline void packet_hang(void *packet, uint32_t *entry) {
    enum { LINK = 0x00FFFFFF };
    uint32_t *tag = packet;
    *tag = (*tag & ~LINK) | (*entry & LINK);
    *entry = (*entry & ~LINK) | (ADDRESS(packet) & LINK);
}

#endif

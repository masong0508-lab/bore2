/* BIOS-layout packet consumed by the shared game's PADTYPE/read_pad path.
 * Maple axes have already been shifted from -128..127 to 0..255. */
#pragma once
#include <stdint.h>

static inline void dc_pad_packet(uint8_t out[8], uint16_t buttons, int x, int y) {
    out[0] = 0;
    out[1] = 0x73; /* analog pad: two button bytes and both sticks */
    out[2] = (uint8_t)buttons;
    out[3] = (uint8_t)(buttons >> 8);
    out[4] = out[5] = 128; /* Dreamcast has no right stick. */
    out[6] = (uint8_t)x;
    out[7] = (uint8_t)y;
}

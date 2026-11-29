/* The shared game must see the Dreamcast stick as a PS1 left analog stick.
 * These packets also protect the existing active-low button mapping. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../dc_pad.h"
#include "../psx/psxpad.h"

int main(void) {
    uint8_t guarded[10];
    uint8_t *p = guarded + 1;
    static const uint8_t neutral[8] = { 0, 0x73, 0xff, 0xff, 128, 128, 128, 128 };
    static const uint8_t northwest[8] = { 0, 0x73, 0xff, 0xff, 128, 128, 0, 0 };
    static const uint8_t southeast[8] = { 0, 0x73, 0xff, 0xff, 128, 128, 255, 255 };
    static const uint8_t buttons_and_stick[8] = { 0, 0x73, 0xf6, 0xbe, 128, 128, 0, 255 };

    memset(guarded, 0xa5, sizeof guarded);
    dc_pad_packet(p, 0xffff, 128, 128);
    assert(memcmp(p, neutral, sizeof neutral) == 0);
    dc_pad_packet(p, 0xffff, 0, 0);
    assert(memcmp(p, northwest, sizeof northwest) == 0);
    dc_pad_packet(p, 0xffff, 255, 255);
    assert(memcmp(p, southeast, sizeof southeast) == 0);
    /* Select, Start, L2 and A/Cross retain their bits while the stick moves. */
    dc_pad_packet(p, 0xbef6, 0, 255);
    assert(memcmp(p, buttons_and_stick, sizeof buttons_and_stick) == 0);
    PADTYPE pad;
    memset(&pad, 0, sizeof pad);
    memcpy(&pad, p, 8);
    assert(pad.stat == 0 && pad.type == 7 && pad.len == 3);
    assert(pad.btn == 0xbef6 && pad.ls_x == 0 && pad.ls_y == 255);
    assert(pad.rs_x == 128 && pad.rs_y == 128);
    assert(guarded[0] == 0xa5 && guarded[9] == 0xa5);

    for (unsigned bit = 0; bit < 16; bit++) {
        uint16_t buttons = (uint16_t)~(1u << bit);
        dc_pad_packet(p, buttons, 150, 110);
        assert((uint16_t)(p[2] | (uint16_t)p[3] << 8) == buttons);
        assert(p[4] == 128 && p[5] == 128);
        assert(p[6] == 150 && p[7] == 110);
    }
    puts("Dreamcast analog packets: neutral, extremes and all button bits PASS");
    return 0;
}

#ifndef BORE2_DS_DOG_PORTRAIT_H
#define BORE2_DS_DOG_PORTRAIT_H

/* The portrait and the live dog share their fur colors. Palette order
 * follows the adoption screen. A contrasting ear color doubles as the
 * saddle and eye patch on the black-and-white coat. */
typedef struct { u16 fur, light, shade, ear, fold; } DsDogFur;
static const DsDogFur ds_dog_furs[] = {
    { C15(20,13, 6), C15(27,19,11), C15(16, 9, 5), C15(13, 8, 3), C15(19,11, 5) }, /* Brown */
    { C15(30,23,10), C15(31,28,17), C15(26,16, 6), C15(21,12, 4), C15(28,18, 6) }, /* Honey */
    { C15(29,30,31), C15(31,31,31), C15(24,26,29), C15(19,21,26), C15(26,27,30) }, /* Snow */
    { C15( 9,10,13), C15(16,17,20), C15( 7, 7,10), C15( 5, 5, 8), C15(11,12,16) }, /* Coal */
    { C15(27,11, 5), C15(31,17, 7), C15(21, 7, 4), C15(16, 5, 3), C15(23, 8, 4) }, /* Copper */
    { C15(30,30,29), C15(31,31,31), C15(24,24,25), C15( 6, 6, 9), C15(12,12,16) }  /* Patches */
};

static void draw_dog_portrait(int x, int y, int coat, int ears, int size) {
    /* 32-pixel artwork, with one mirrored ear layer. X/Y mark the
     * optional eye patch. Dots leave the underlying UI untouched. */
    static const char face[32][32] = {
        "................................",
        "................................",
        "................................",
        "................KK..............",
        ".............KKKHHK.............",
        "..........KKKHHHHHKKKK..........",
        "........KKHHHFHHHHHXXXKK........",
        ".......KHHHFFFFFFFFXXXXYK.......",
        "......KHHFFFFFFFFFXXXXXXYK......",
        ".....KHHFFFFFFFFFXXXXXXXXYK.....",
        ".....KHFFFFFFFFFFXXXXXXXXXK.....",
        "....KHHFFHHHFFFFFXXXHHHXXXYK....",
        "....KHFFFFFFFFFFFXXXXXXXXXYK....",
        "....KFFFFKKKFFFFFXXXKKKXXXYK....",
        "....KFFFKWWKKFFFFFXKWWKKXXYK....",
        "....KFFFKWWKKFFMMFXKWWKKXXYK....",
        "....KFFFKKKKKFMMMMXKKKKKXXYK....",
        "...KSFFFKGGKMMMMMMMMKGGKXXYYK...",
        "...KSFFPPMMMMKGGKKMMMMMPPYYSK...",
        "....KSFFMMMMMMKKKKMMMMMMFFSK....",
        ".....KSSMMMMMMMKKMMMMMMMSSK.....",
        "....KSSSMMMKMMKKKKMMKMMMSSSK....",
        ".....KKSSNMMKKTTTTKKMMNSSKK.....",
        ".......KKSSNMMKTTKMMNSSKK.......",
        ".......KDKKSSNKLLKNSSKKDK.......",
        ".......KDCCKKKKKKKKKKCCDK.......",
        "......KFSKDCCCKAAKCCCDKSFK......",
        ".....KHFFFKKKKAOAAKKKKFFFSK.....",
        ".....KHFFSFFNKAAAAKNFFSFFSK.....",
        "....KMMMNKSFFMKKKKMFFSKNMMMK....",
        "....KNMNNKNSSMMMMMMSSNKNNMNK....",
        ".....KKKKKKKKKKKKKKKKKKKKKK....."
    };
    static const char ear[3][20][10] = {
        { /* Pointy */
            "..........",
            "...KK.....",
            "..KEEK....",
            "..KDEEK...",
            "..KDIEEK..",
            "..KDIPEEK.",
            "..KDIIPDDK",
            "..KDIIDDK.",
            "..KDIDDK..",
            "..KDDDK...",
            "...KDK....",
            "...KK....."
        },
        { /* Floppy */
            "..........",
            "..........",
            "..........",
            "..........",
            "..........",
            "..........",
            ".....KKKK.",
            "....KEEEDK",
            "...KEEDDDK",
            "..KEEDDDKS",
            ".KEEDDDDKS",
            ".KEDDDDKS.",
            "KEDDDDKS..",
            "KEDDDDKS..",
            "KEDDDDKS..",
            "KEDDDDKS..",
            "KDDDDDKS..",
            ".KDDDKS...",
            ".KDDDKS...",
            "..KKKS...."
        },
        { /* Button */
            "..........",
            "..........",
            "..........",
            "..........",
            ".....KKKK.",
            "....KEEEEK",
            "..KKEEEEEE",
            ".KDEEEEDDK",
            ".KDEEDDDKS",
            "..KDDDDKS.",
            "..KDDDKS..",
            "...KDKS...",
            "....KS...."
        }
    };
    if ((unsigned)coat >= 6) coat = 0;
    if ((unsigned)ears >= 3) ears = 0;
    if ((unsigned)size >= 3) size = 1;
    const DsDogFur *f = &ds_dog_furs[coat];
    const u16 colors['Y' - 'A' + 1] = {
        ['F'-'A'] = f->fur, ['H'-'A'] = f->light, ['S'-'A'] = f->shade,
        ['D'-'A'] = f->ear, ['E'-'A'] = f->fold,
        ['X'-'A'] = coat == 5 ? f->fold : f->fur,
        ['Y'-'A'] = coat == 5 ? f->ear : f->shade,
        ['I'-'A'] = C15(26,10,10), ['P'-'A'] = C15(31,17,15),
        ['M'-'A'] = C15(31,29,24), ['N'-'A'] = C15(27,22,17),
        ['K'-'A'] = C15( 3, 2, 5), ['W'-'A'] = C15(31,31,31),
        ['G'-'A'] = C15(12,12,16), ['T'-'A'] = C15(28, 6,10),
        ['L'-'A'] = C15(31,13,16), ['C'-'A'] = C15( 4,25,26),
        ['A'-'A'] = C15(31,21, 4), ['O'-'A'] = C15(31,31,23)
    };
    /* Integer edge positions keep adjoining runs flush at every size.
     * All three sizes share a foot line within the 64 x 64 portrait. */
    int span = 48 + size * 8;
    x += (64 - span) / 2;
    y += 64 - span;
    for (int row = 0; row < 32; ++row) {
        int top = row * span / 32, next = (row + 1) * span / 32;
        int left = 0;
        char last = '.';
        for (int col = 0; col <= 32; ++col) {
            char ch = col < 32 ? face[row][col] : '.';
            int side = col < 16 ? col : 31 - col;
            if (row < 20 && (unsigned)side < 10) {
                char overlay = ear[ears][row][side];
                if (overlay && overlay != '.') ch = overlay;
            }
            if (ch == last) continue;
            int right = col * span / 32;
            if (last != '.') rect(x + left, y + top, right - left, next - top, colors[last - 'A']);
            left = right;
            last = ch;
        }
    }
}

#endif

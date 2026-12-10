#ifndef BORE_SCORE_MIX_H
#define BORE_SCORE_MIX_H

/* In-game score balance, Q7 throughout. DS has already normalized velocity
 * and quantized pan. BSQ2 retains the composer's original L/R bus gains.
 * Resolve the layout once per deck or loaded song, never per output sample.
 * No changes to the note clock, instrument IDs, stored banks or save IDs. */
typedef struct { unsigned char ds, spu, width; } ScoreMix;
static inline int score_mix_index(int id, int count) {
    if (id < 0 || id >= count || (count != 52 && count < 126) || count > 128) return -1;
    return count == 127 && id == 126 ? 127 : id;
}

static const ScoreMix score_mix_rows[] = {
    {132, 60,163}, /*   0 THE DIPPER MAN */
    {127, 54,122}, /*   1 EARTH AND THE SPACE CITIZENS */
    {134,105,116}, /*   2 AMIGA MUSIC */
    {100, 39,163}, /*   3 EMERGENCY ON THE DANCE FLOOR */
    {134, 90,139}, /*   4 EMERGENCY (ORIGINAL) */
    {129,110,120}, /*   5 TREE-AGE IN ACTION */
    {116, 27,124}, /*   6 MELTDOWN IN MARS */
    {106, 32,132}, /*   7 WORTHLESS CLOUDS */
    {106, 35,131}, /*   8 SUNMAN SUNRISE */
    {103, 45,142}, /*   9 GOTTCHO BARRACHO */
    {119, 99,132}, /*  10 GOTTCHO BARRACHO (ORIGINAL) */
    {103, 46,142}, /*  11 AN ODE TO THE SPANISH FLEXICODE */
    {116, 43,143}, /*  12 MI CORA ZONE */
    {118, 45,151}, /*  13 EXCUSES */
    {116, 46,153}, /*  14 WHISTLER MAN */
    {114, 46,136}, /*  15 WHISTLER MAN (ORIGINAL) */
    { 94, 52,160}, /*  16 THE CYNICAL SYNDICATION */
    {104, 51,163}, /*  17 HOT DAMN */
    {104, 49,143}, /*  18 HOT DAMN (ORIGINAL) */
    {119, 52,163}, /*  19 AIM AND SHOOT */
    {120, 51,163}, /*  20 THE MAGIC ACT */
    {116, 51,153}, /*  21 NURSERY TIME */
    {132, 97,130}, /*  22 TREE-AGE IN ACTION (ORIGINAL) */
    {110, 42,120}, /*  23 TREE-AGE IN ACTION (FAST) */
    {113, 46,120}, /*  24 TREE-AGE IN ACTION (FAST) (ORIG */
    {105, 49,163}, /*  25 CONDENSED MUSIC */
    {116, 55,131}, /*  26 COCAINE COLA */
    {149, 65,124}, /*  27 COCAINE COLA (ORIGINAL) */
    {109, 46,153}, /*  28 STAGED THE FULL PERFORMANCE */
    {105, 39,123}, /*  29 CLOSER TO THE END */
    {110, 42,121}, /*  30 CLOSER TO THE END (ORIGINAL) */
    {115, 33,163}, /*  31 THE TICKING BOMB */
    {105, 50,159}, /*  32 MISTER QUICKBULLET */
    {112, 51,144}, /*  33 OVER MY VOICE */
    {118, 80,123}, /*  34 YOU'RE WINNER (ORIGINAL) */
    {110, 87,163}, /*  35 OHIO HOE */
    {112, 73,122}, /*  36 ANOTHER CIGARETTE */
    {129,164,118}, /*  37 CLOSER TO THE END (DEMO) */
    {132, 91,143}, /*  38 CONDENSED MUSIC (DEMO) */
    {139,112,119}, /*  39 EXCUSES (DEMO) */
    {100, 65,123}, /*  40 NURSERY TIME (DEMO) */
    {106, 63,121}, /*  41 ODE TO MEXICODE (DEMO) */
    {140, 97,124}, /*  42 STAGED (DEMO) */
    {123, 86,122}, /*  43 SUNMAN (DEMO) */
    {130, 99,119}, /*  44 THE MAGIC ACT (DEMO) */
    {119, 90,121}, /*  45 THE TICKING BOMB (DEMO) */
    {117, 71,123}, /*  46 WHISTLER MAN (DEMO) */
    {123, 81,132}, /*  47 CYNICALLER MADNESS */
    {138, 38,143}, /*  48 HERE TODAY GONE TOMORROW */
    {131, 79,128}, /*  49 HERE TODAY (MISSY'S SONG) */
    {126, 64,143}, /*  50 HERE TODAY (FULL VERSION) */
    {128, 90,118}, /*  51 HERE TODAY (ORIGINAL) */
    {149,142,131}, /*  52 SUNDAY ON ELM STREET */
    {147,117,133}, /*  53 THE LAST BUS */
    {140,115,134}, /*  54 PAVEMENT PARADE */
    {149,122,135}, /*  55 BLUE HOUR AT THE PIER */
    {132, 92,139}, /*  56 MARKET DAY */
    {149,125,134}, /*  57 ROOFTOPS AFTER RAIN */
    {139,108,134}, /*  58 NEON SKATE NIGHT */
    {147,120,134}, /*  59 ISLAND MORNING */
    {149,132,132}, /*  60 THE MORNING CUP */
    {149,136,132}, /*  61 BETWEEN THE SHELVES */
    {131, 93,136}, /*  62 ONE MORE LAP */
    {149,120,133}, /*  63 POOL REFLECTIONS */
    {149,138,132}, /*  64 AFTER THE CREDITS */
    {144,111,135}, /*  65 THE HARVEST TABLE */
    {149,118,133}, /*  66 GREENWAY AFTERNOON */
    {133,100,135}, /*  67 TOKEN RUSH */
    {149,138,131}, /*  68 GALLERY IN GOLD */
    {149,143,131}, /*  69 QUIET CHECK IN */
    {148,120,132}, /*  70 FIRST BELL */
    {149,113,133}, /*  71 VIEW FROM ORBIT */
    {149,123,132}, /*  72 FIRST LIGHT ON ELM */
    {145,113,134}, /*  73 COMMUTER EXPRESS */
    {139,112,135}, /*  74 OPEN THE SHOPS */
    {149,120,135}, /*  75 LOW TIDE SUNRISE */
    {134, 93,139}, /*  76 UNPACKING THE STALLS */
    {149,135,132}, /*  77 TOOLS IN THE SUN */
    {140,110,134}, /*  78 WHEELS BEFORE SCHOOL */
    {149,133,133}, /*  79 COCONUT BREAKFAST */
    {147,120,135}, /*  80 ESPRESSO AT DAWN */
    {149,129,134}, /*  81 THE READING ROOM */
    {132, 96,138}, /*  82 WARM UP CIRCUIT */
    {149,122,133}, /*  83 SUN ON THE LANES */
    {149,130,133}, /*  84 EARLY SCREENING */
    {149,125,133}, /*  85 WATER THE SEEDLINGS */
    {149,133,134}, /*  86 MORNING BIRDS */
    {142,117,134}, /*  87 FIRST HIGH SCORE */
    {149,136,132}, /*  88 OPEN THE GALLERY */
    {149,152,131}, /*  89 BREAKFAST RECEPTION */
    {149,128,133}, /*  90 WALK TO SCHOOL */
    {149,126,132}, /*  91 FIRST LIGHT TELESCOPE */
    {149,164,133}, /*  92 PORCH LIGHTS */
    {149,157,136}, /*  93 THE MIDNIGHT ROUTE */
    {149,163,135}, /*  94 STREET LAMPS */
    {149,164,135}, /*  95 TIDE AFTER DARK */
    {149,133,140}, /*  96 CLOSING THE MARKET */
    {149,164,134}, /*  97 WORKSHOP LAMPLIGHT */
    {149,152,136}, /*  98 AFTER HOURS SKATE */
    {149,164,135}, /*  99 CAMPFIRE ABOVE THE SEA */
    {149,164,135}, /* 100 LAST CUP */
    {149,164,135}, /* 101 BOOKS AT CLOSING */
    {149,127,138}, /* 102 LAST REP */
    {149,164,134}, /* 103 THE QUIET POOL */
    {149,164,131}, /* 104 LATE SHOW */
    {149,164,134}, /* 105 FARMHOUSE SUPPER */
    {149,164,135}, /* 106 FIREFLIES ON THE PATH */
    {149,143,136}, /* 107 ARCADE AFTER DARK */
    {149,164,133}, /* 108 AFTER THE EXHIBITION */
    {149,164,133}, /* 109 HOTEL LOBBY AT NIGHT */
    {149,164,133}, /* 110 EMPTY CLASSROOMS */
    {149,159,134}, /* 111 CONSTELLATIONS */
    {149,136,133}, /* 112 SATURDAY ON ELM */
    {142,121,134}, /* 113 SUNDAY STREET FAIR */
    {147,119,134}, /* 114 BRUNCH TABLE */
    {149,126,133}, /* 115 WEEKEND BOOK CLUB */
    {133, 98,137}, /* 116 THE FITNESS MEET */
    {149,121,133}, /* 117 FAMILY SWIM */
    {149,123,132}, /* 118 FESTIVAL MATINEE */
    {148,123,132}, /* 119 THE PRODUCE FAIR */
    {149,129,133}, /* 120 PICNIC IN THE PARK */
    {142,118,133}, /* 121 SCOREBOARD SATURDAY */
    {149,133,132}, /* 122 OPEN STUDIO */
    {149,143,131}, /* 123 RESORT WEEKEND */
    {149,133,132}, /* 124 COMMUNITY SCHOOL DAY */
    {149,113,132}, /* 125 SCIENCE OPEN HOUSE */
    {124, 98,126}, /* 126 DUCK & COVER */
    {149,122,163}, /* 127 YOU'RE A WINNER V9 */
};

/* Per-instrument level within the arrangement. Keep original and demo
 * versions independent. Slot 24 and 25 in V9 alternate the lead pages. */
static inline int score_mix_trim(int id, int count, int instrument) {
    if ((unsigned)instrument >= 32) return 128;
    switch (score_mix_index(id, count)) {
    case 3: { /* EMERGENCY ON THE DANCE FLOOR */
        static const unsigned char v[] = {131,133,126,130,127,120,137,132,125,124,129,132,128,130,122};
        return instrument < 15 ? v[instrument] : 128;
    }
    case 19: { /* AIM AND SHOOT */
        static const unsigned char v[] = {128,143,126,135,143,126,123,133,135,116,134,129,131,132,139,130,124};
        return instrument < 17 ? v[instrument] : 128;
    }
    case 31: { /* THE TICKING BOMB */
        static const unsigned char v[] = {131,140,141,126,134,115,129,126,137,141,129,138,139,137,122};
        return instrument < 15 ? v[instrument] : 128;
    }
    case 32: { /* MISTER QUICKBULLET */
        static const unsigned char v[] = {130,136,132,134,129,128,124,131,124,128,124,122,122,128,129,127,128,128,128,138,134,125,123,135,115,134,126,124,136};
        return instrument < 29 ? v[instrument] : 128;
    }
    case 35: { /* OHIO HOE */
        static const unsigned char v[] = {130,131,134,129,123,125,124,125,121,122,125,124,131,134,133,132,135,135,136,132};
        return instrument < 20 ? v[instrument] : 128;
    }
    case 47: { /* CYNICALLER MADNESS */
        static const unsigned char v[] = {128,128,125,128,128,124,125,128,136,132,129,128,128,134,125};
        return instrument < 15 ? v[instrument] : 128;
    }
    case 127: { /* YOU'RE A WINNER V9 */
        static const unsigned char v[] = {128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,135,135};
        return instrument < 26 ? v[instrument] : 128;
    }

    default: return 128;
    }
}

static inline int score_mix_scaled(int x, int scale) {
    return x < 0 ? -((-x * scale + 64) >> 7) : ((x * scale + 64) >> 7);
}

static inline void score_mix_bus(int id, int count, int bus, int *left, int *right) {
    int idx = score_mix_index(id, count);
    if (idx < 0 || (unsigned)bus >= 7) return;
    ScoreMix p = score_mix_rows[idx];
    int sum = *left + *right;
    int side = score_mix_scaled(*left - *right, p.width);
    if (side > sum) side = sum;
    if (side < -sum) side = -sum;
    *left = ((sum + side) * p.spu + 128) >> 8;
    *right = ((sum - side) * p.spu + 128) >> 8;
}

static inline void score_mix_ds(int id, int count, int instrument, int *volume, int *pan) {
    int idx = score_mix_index(id, count);
    if (idx < 0) return;
    ScoreMix p = score_mix_rows[idx];
    int v = (*volume * p.ds * score_mix_trim(id,count,instrument) + 8192) >> 14;
    int pos = 64 + score_mix_scaled(*pan - 64,p.width);
    /* Keep center stable. Ease the loudest accents into the 7-bit range. */
    if (v > 102) v = 102 + (((v - 102) * 3 + 4) >> 3);
    *volume = v > 127 ? 127 : (v == 0 && *volume != 0 ? 1 : v);
    *pan = pos < 0 ? 0 : pos > 127 ? 127 : pos;
}
#endif

#ifndef BORE2_DS_PACING_H
#define BORE2_DS_PACING_H

/* Active simulation ticks, independent of render passes and menu time.
 * One tick is one VBlank at 1x. Keep signed animation arithmetic bounded
 * when a session runs continuously for several days. The rollover period
 * is divisible by every need interval (including RTC and social), 128,
 * 70 and 240, so wrapping cannot create or skip a scheduled decay. */
#define DS_PACING_TICK_MAX 47376000u
#define DS_DAY_DEFAULT 4
#define DS_DAY_CHOICES 8
#define DS_PACING_SAVE_SIZE 12
#define DS_PACING_VERSION 1  /* option indices */
#define DS_PHASE_VERSION 2   /* saved sub-minute timing */
typedef struct { unsigned int ticks, minute_ticks; } DsPacing;

static int ds_day_index(int value) {
    return value >= 0 && value < DS_DAY_CHOICES ? value : DS_DAY_DEFAULT;
}
static int ds_day_ticks(int value) {
    int day = ds_day_index(value);
    return day == DS_DAY_DEFAULT ? 360 : 15 << day;
}
static int ds_day_minutes(int value) { return ds_day_ticks(value) * 2 / 5; }
static int ds_need_interval(int value, int realtime) {
    static const unsigned short normal[4] = { 0, 12000, 6000, 3000 };
    static const unsigned short rtc[4] = { 0, 31500, 15750, 10575 };
    if (value < 0 || value > 3) value = 2;
    return realtime ? rtc[value] : normal[value];
}
static void ds_pacing_normalize(DsPacing *p, int day) {
    if (p->ticks > DS_PACING_TICK_MAX) p->ticks = 0;
    if (p->minute_ticks >= (unsigned)ds_day_ticks(day)) p->minute_ticks = 0;
}
/* Rescale elapsed fraction, not simulation ticks. Floor to the nearest
 * representable tick so changing a setting never grants a game minute.
 * Max product is 1919*1920, well within a 32-bit unsigned int. */
static void ds_pacing_retime(DsPacing *p, int old_day, int new_day) {
    unsigned old_per = (unsigned)ds_day_ticks(old_day);
    unsigned new_per = (unsigned)ds_day_ticks(new_day);
    ds_pacing_normalize(p, old_day);
    if (old_per != new_per) p->minute_ticks = p->minute_ticks * new_per / old_per;
}
static int ds_pacing_next(DsPacing *p) {
    p->ticks = p->ticks >= DS_PACING_TICK_MAX ? 1u : p->ticks + 1u;
    return (int)p->ticks;
}
static int ds_pacing_minute(DsPacing *p, int day) {
    unsigned int per = (unsigned)ds_day_ticks(day);
    if (p->minute_ticks >= per) p->minute_ticks = 0;
    if (++p->minute_ticks < per) return 0;
    p->minute_ticks = 0;
    return 1;
}

/* Optional trailing PC block. Existing readers finish their known blocks
 * before it; no existing save structure or option index moves. Explicit
 * little-endian bytes also let host tests read exactly the cartridge data. */
static int ds_pacing_pack(const DsPacing *p, unsigned char *out, int cap) {
    if (!out || cap < DS_PACING_SAVE_SIZE || p->ticks > DS_PACING_TICK_MAX ||
        p->minute_ticks >= (unsigned)ds_day_ticks(DS_DAY_CHOICES - 1)) return 0;
    out[0] = 'P'; out[1] = 'C'; out[2] = 8; out[3] = 0;
    out[4] = DS_PHASE_VERSION; out[5] = 0;
    out[6] = (unsigned char)p->minute_ticks;
    out[7] = (unsigned char)(p->minute_ticks >> 8);
    for (int k = 0; k < 4; k++) out[8 + k] = (unsigned char)(p->ticks >> (8 * k));
    return DS_PACING_SAVE_SIZE;
}
static int ds_pacing_restore(DsPacing *p, const unsigned char *in, int len, int day) {
    p->ticks = p->minute_ticks = 0;
    if (!in || len < DS_PACING_SAVE_SIZE || in[0] != 'P' || in[1] != 'C' ||
        in[2] != 8 || in[3] || (in[4] != 1 && in[4] != DS_PHASE_VERSION) || in[5]) return 0;
    unsigned int phase = (unsigned)in[6] | (unsigned)in[7] << 8;
    unsigned int ticks = 0;
    for (int k = 0; k < 4; k++) ticks |= (unsigned)in[8 + k] << (8 * k);
    // Version 1 used 240 ticks on the default day. Preserve the fraction
    // already earned, including saves made one tick before a minute.
    unsigned per = (unsigned)ds_day_ticks(day);
    unsigned old_per = in[4] == 1 && ds_day_index(day) == DS_DAY_DEFAULT ? 240u : per;
    if (phase >= old_per || ticks > DS_PACING_TICK_MAX) return 0;
    if (old_per != per) phase = phase * per / old_per;
    p->ticks = ticks; p->minute_ticks = phase;
    return DS_PACING_SAVE_SIZE;
}
#endif

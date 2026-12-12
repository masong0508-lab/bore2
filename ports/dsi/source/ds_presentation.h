#ifndef BORE_DS_PRESENTATION_H
#define BORE_DS_PRESENTATION_H

/* One footfall per tile (16 units), eight poses per cycle. A turn on
   a tile centre preserves the phase even when travel changes sign.
   Positive lift raises the right shoe, negative raises the left. */
typedef struct { int pose, swing, lift; } DsStride;
static inline DsStride ds_stride(int x, int y, int facing, int moving) {
    static const signed char swing[] = {112, 78, 0, -78, -112, -78, 0, 78};
    static const signed char lift[] = {0, -29, -42, -29, 0, 29, 42, 29};
    if (!moving) return (DsStride){0, 0, 0};
    unsigned distance = (unsigned)x + (unsigned)y;
    int k = ((facing < 2 ? distance : 0u - distance) >> 2) & 7;
    return (DsStride){k + 1, swing[k], lift[k]};
}

// Street directions are east, south, west, north. These walkers advance
// one sixteenth at a time. Interpolate the household poses between keys
// and keep the shorter legs under the hips. Stops plant both feet.
static inline DsStride ds_street_stride(int x,int y,int dir,int stopped){
    if(stopped)return (DsStride){0,0,0};
    int sign=dir<2?1:-1;
    unsigned blend=((unsigned)(x+y)*sign)&3;
    DsStride a=ds_stride(x,y,dir^1,1),b=ds_stride(x+4*sign,y,dir^1,1);
    int t=(int)blend;
    return (DsStride){a.pose,(a.swing*(4-t)+b.swing*t)/8,(a.lift*(4-t)+b.lift*t)/4};
}

/* Day, sunset, night and mint remain fixed presets. Auto interpolates
   the same sky and light palettes, including in real-time clock mode. */
typedef struct { int from, to, weight; } DsSky;
static inline DsSky ds_sky(int minutes, int setting, int realtime) {
    if (!realtime && (unsigned)setting < 4) return (DsSky){setting, setting, 0};
    int t = minutes % 1440, a, b, start, duration;
    if (t < 300 || t >= 1245) return (DsSky){2, 2, 0};
    if (t < 390) { a = 2; b = 1; start = 300; duration = 90; }
    else if (t < 480) { a = 1; b = 0; start = 390; duration = 90; }
    else if (t < 1020) return (DsSky){0, 0, 0};
    else if (t < 1125) { a = 0; b = 1; start = 1020; duration = 105; }
    else { a = 1; b = 2; start = 1125; duration = 120; }
    int f = (t - start) * 256 / duration;
    return (DsSky){a, b, f * f * (768 - 2 * f) >> 16};
}
#endif

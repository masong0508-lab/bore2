#pragma once
// Rectangular roof profile in caller's units. The cap limits the rise, while
// the planes meet at the ridge even on wide and odd-sized buildings.
/* Storage uses the original world style ids (2 is a player-authored flat
 * roof). The same address gives each generated building its silhouette. */
static inline int bore_generated_roof(unsigned h,int w,int d,int upper){
    if(upper>=2)return (h&3u)==0?0:(w>d && (h&4u))?3:1;
    if(w>d && ((h>>10)&3u)==0)return 3; /* a gable facing the street */
    return (h>>2)&1u;
}
typedef struct { int x,z,run; } BoreRoofRun;
static inline BoreRoofRun bore_roof_run(int w,int d,int style,int cap){
    BoreRoofRun r={0,0,0};
    if(w<=0||d<=0||cap<=0||style<1||style>3)return r;
    int along_x=style!=3&&w>=d;
    int short_side=style==3?w:w<d?w:d;
    int half=short_side/2;
    r.run=half>cap?cap:half;
    // Short hip ends retain a visible ridge even on a square building.
    int end=style==1?half/2:0;
    r.x=along_x?end:half;
    r.z=along_x?half:end;
    return r;
}

// Signed distance to a roof face plane (negative world Y is up).
// Use the same world-space decision for the fast and clipped paths so
// entering a projection guard band does not change visible roof faces.
static inline int bore_roof_face_visible(int above,int outside,int inset,int rise){
    return (long long)above*inset+(long long)outside*rise>0;
}

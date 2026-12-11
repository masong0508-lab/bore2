#pragma once
// Interleaved position and lit material RGB; each three vertices are a triangle.
// One bounded window, local coordinates measured in native BORE tiles.
#define BORE_SCENE_RADIUS 4
#define BORE_SCENE_MAX_VERTICES 400000
// Per triangle: 0 is plain paint; each material has an X and a Z orientation.
enum { BMAT_PLAIN, BMAT_SLATE=1, BMAT_METAL=3, BMAT_BRICK=5, BMAT_SIDING=7 };
typedef struct {float *v; unsigned char *surface; int count,capacity,failed; unsigned height_samples,height_hits,roof_sections,roof_tiles,hill_reads,border_hits;} BoreMesh;
int bore_scene_build(int cx,int cy,int radius,BoreMesh *out);
void bore_scene_free(BoreMesh *m);

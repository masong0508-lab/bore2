// save: the game on a memory card. The saving code of each part (sim.c, world.c, pop.c, island.c, main.c) writes through the
// sv_ calls and reads back through the ld_ ones; save.c does the card, the header and the packing.
#pragma once
#include "common.h"
#include "look.h"

void sv_u8(int v);  void sv_u16(int v);  void sv_u32(u32 v);  void sv_n(const void *p, int n);
void sv_rle(const void *p, int n);                // n bytes, packed (runs of the same byte cost two)
int  ld_u8(void);   int  ld_u16(void);   u32 ld_u32(void);    void ld_n(void *p, int n);
void ld_rle(void *p, int n);
void ld_rle_skip(int n);                         // validate and consume obsolete packed fields
void sv_str(const char *s, int cap);              // a text of at most cap bytes
void ld_str(char *s, int cap);
void ld_fail(void);
int  rle_pack(const void *p, int n, u8 *out, int cap);   // sv_rle's packing, into memory: the length (-1: no room)
int  rle_unpack(const u8 *in, void *p, int n);           // ... and back: the packed bytes used                               // the save cannot be used (it says so when the read is done)

#define SAVE_SLOTS 3
typedef struct { char name[NAME_LEN]; u16 day; u8 nsims, zone; s32 cash; u32 order; } SaveInfo;
void save_set_info(const SaveInfo *i);            // (before save_write)
int  save_info(int slot, SaveInfo *out);          // 1: a save of this version is in that slot
/* Main now owns v57 for native peer meetings. Append legacy records
   in v58/v59. Old candidate v57/v58 are recognized by their BL packet
   length instead of the PE header at the end of the world body. */
#define SAVE_WORLD_VERSION 57
#define SAVE_LEGACY_VERSION 58
#define SAVE_LEGACY_ROSTER_VERSION 59
int  save_write_version(int slot, void (*body)(void), int version);
int  save_write(int slot, void (*body)(void));    // 1: saved
int  save_delete(int slot);                       // 1: that slot is empty now
int  save_read(int slot, void (*body)(void));     // 1: read (the body ran)
extern int save_ver;                              // the version of the save being read
const char *save_error(void);                     // what went wrong, in a few plain words

int save_format(void);   // the save file's version

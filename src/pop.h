// pop: the people of SAN BOREAS. 874 households, every one of them generated for the save and kept track of: who lives
// where (some homes stay empty), who they are (singles, an old man on his own, couples, roommates, young families, big
// families, single parents, three generations under one roof), what they do (jobs at the shops, diners, offices, inns,
// pools, schools, arcades and gyms of their town; school for the kids), and where each of them is right now (asleep, at home,
// at work, at school, out at the park, the pool, the diner...), worked out from the clock.
// The ones whose whereabouts fall inside the map window around you are brought to life as citizens (citizens.c).
#pragma once
#include "common.h"
#include "look.h"

#define NFAM    1234              // the most households any build holds: PACKED on 8 MB (874 as SAN BOREAS always was: the PEOPLE dial's NORMAL)
#define NFAM_2MB 999              // PACKED on a plain 2 MB machine
#define NFAM_NORMAL 874
#define PER_MAX 5200              // the most people any build holds (8 MB: room for the biggest households)
#define PER_2MB 3700
enum { HK_SINGLE, HK_OLDTIMER, HK_COUPLE, HK_RETIRED, HK_ROOMMATES, HK_YOUNGFAM, HK_BIGFAM, HK_SINGLEPARENT, HK_THREEGEN, HK_N };
enum { AT_SLEEP, AT_HOME, AT_WORK, AT_SCHOOL, AT_OUT };

typedef struct { u16 bx, by; u8 unit, n; u16 first; u16 sur; u8 set, kind; } Fam;
typedef struct { u32 seed; u16 job; u8 stage : 3, trait : 5; u8 flags, slot; s8 rel, rom; u8 hp : 7, met : 1; } Per;   // 12 bytes (met: has had anything to do with you, ever: the save keeps it with hp) (the household: pop_fam_of, by where they sit in the list; the work shift: from the seed)
typedef struct { u16 bx, by; u8 lot, set; } Place;
#define PF_HOMEBODY 1
#define PF_GONE     2                 // moved in with you, or otherwise out of the world (hp 0: passed away)
#define PF_DAY      4                 // flags bits 2..7: days lived in this life stage (growing up, like your own household)

extern Fam *pop_fam;   // (a small array on 2 MB, a bigger one past the first 2 MB on 8 MB: pop_famcap and pop_percap say how many fit)
extern Per *pop_per;
extern int pop_famcap, pop_percap;
int pop_households(int dial);   // how many homes are lived in for a PEOPLE dial (0..5): 5 is PACKED, 1234 on 8 MB, 999 on 2 MB
extern int pop_nper, pop_nplace;
extern Place pop_place[];

extern int pop_people, pop_famsize;   // CREATE A WORLD: how many homes are lived in (0 FEW .. 3 NORMAL, as always, .. 5 PACKED: 1234 homes on 8 MB, 999 on 2 MB) and household size (0 SMALL, 1 MIXED, 2 BIG, 3 HUGE)
int  pop_fam_of(int p);
int  pop_move_out(const Bore *b, int near_bx, int near_by, int avoid_bx, int avoid_by, int rel);   // a Bore of yours to a home of their own in town: their pid (-1 none)
const u8 *pop_custom_look(int pid, char *first, char *last);   // a moved-out Bore's own looks and names (0: an ordinary townie)
void pop_custom_save(void);
void pop_custom_load(void);                                     // the household person p belongs to
void pop_new(u32 seed, void *scratch, u32 scratch_bytes);   // a new life: everyone, from the seed (after bm_new)
int  pop_family_at(int bx, int by, int unit);               // who lives in that home (-1: nobody)
void pop_family_kinds(int f, u8 *adults, u8 *kids, u8 *teens, u8 *elders, u8 *couple);
int  pop_where(int p, int *place);                          // AT_*; place: the place index (work, school, out), else -1
void pop_counts_where(int counts[5]);                      // all AT_* totals in one pass, excluding PF_GONE, like pop_count_where
int  pop_want(int p);                                       // 0 out, 1 home awake, 2 asleep (what citizens.c's day uses)
s8   pop_offset(int p);                                     // minutes early or late (no household moves as one)
const char *pop_first(int p, char *out);                    // their first name
const char *pop_surname(int f, char *out);
const char *pop_kind_name(int k);                           // "OLD TIMER", "ROOMMATES", ...
const char *pop_trait_name(int t);
const char *pop_job_name(int p, char *out);                 // "COOK AT THE DIPPER DINER", "RETIRED", "STUDENT"
const char *pop_doing(int p, char *out);                    // "ASLEEP AT HOME", "AT WORK: BOREMART", "AT ELM PARK"
int  pop_stage_of(int p);
void pop_tick(void);                                        // once a frame in SAN BOREAS: bring people in the window to life
// WHO KNOWS YOU (the scheduler's first tier; see citizens.c): anyone you have met, anyone with feelings about you either way,
// your moved-out Bores, your block's neighbours and your coworkers. The first three are kept on a list (KN_MAX), so pop_tick
// brings them in first and a coarse clock (pop_hour, pop_midnight) keeps their lives going off the map: calls, drifting apart.
int  pop_knows_you(int p);
void pop_know(int p);                                       // (met, or feelings: onto the list)
void pop_seen(int p);                                       // (seen today: no drifting apart)
int  pop_call_friend(int text);                             // completed player call/text: maintain a known offscreen friendship
void pop_hour(void);                                        // once a game hour (sim.c's clock)
void pop_known_rebuild(void);                               // (after a load)
extern int pop_kn_n;
int  pop_count_where(int at);                               // (directory) how many people are asleep / home / at work ...
extern int pop_aging;                                       // (options) the rest of SAN BOREAS grows older too
void pop_midnight(void);                                    // a day older all over SAN BOREAS: birthdays, babies, the old passing, new families
int  pop_alive(int f);                                      // how many of a household still live there
void pop_save(void);                                        // the memory card: what changed since the world began (save.h)
void pop_load(void);                                        // (after pop_new from the same seed)

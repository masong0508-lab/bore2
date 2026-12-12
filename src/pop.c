// pop: see pop.h
#include "pop.h"
#include "save.h"
#include "bigmap.h"
#include "neighborhood_life.h"
#include "look.h"
#include "sim.h"
#include "world.h"
#include "citizens.h"
#include "home.h"
extern int job_bx, job_by;   // (places.h: the workplace's block)

#include "mem8.h"
static Fam fam_small[NFAM_2MB]; static Per per_small[PER_2MB];
Fam *pop_fam = fam_small; Per *pop_per = per_small; int pop_famcap = NFAM_2MB, pop_percap = PER_2MB;
static void pop_arrays(void) {   // 8 MB: the household and people lists live past the first 2 MB, and are bigger (once, before the first world is made)
    static int done; if (done) return; done = 1;
    if (!ram8) return;
    Fam *f = (Fam *)xalloc(sizeof(Fam) * NFAM); Per *p = (Per *)xalloc(sizeof(Per) * PER_MAX);
    if (f && p) { pop_fam = f; pop_per = p; pop_famcap = NFAM; pop_percap = PER_MAX; xrelease(fam_small, sizeof fam_small); xrelease(per_small, sizeof per_small); }
}
int pop_households(int dial) {
    pop_arrays();
    static const u8 lived[4] = { 35, 60, 80, 100 };   // PEOPLE: households, a share of the usual 874 (HUGE: halfway to PACKED)
    int d = dial % 6;
    return d <= 3 ? NFAM_NORMAL * lived[d] / 100 : d == 4 ? (NFAM_NORMAL + pop_famcap) / 2 : pop_famcap;
}
#ifndef PLACE_MAX
#define PLACE_MAX 1800   // (test builds may pass less: the AUTO_CITY world has 1256 places, and a test hook needs the RAM)
#endif
Place pop_place[PLACE_MAX];
int pop_nper, pop_nplace;
static int nfam;
static int ncust;   // (MOVED OUT, at the end)
static u16 set_p0[64], set_pn[64];                 // each town's places: first, count (pop_place is in town order)

static u32 prs;
static u32 pr(void) { prs ^= prs << 13; prs ^= prs >> 17; prs ^= prs << 5; return prs; }
static int prn(int n) { return (int)((pr() >> 4) % (u32)n); }

// ---- names ----
static const char *const fNm[128] = {
    "ADA", "ALF", "AMOS", "ANYA", "ARLO", "BEA", "BEN", "BETTY", "BIFF", "BO", "BRAM", "CASS", "CHET", "CLEO", "COLA", "DALE",
    "DARLA", "DEX", "DIXIE", "DOT", "EARL", "EDNA", "EFFIE", "ELLA", "ENZO", "ETTA", "EZRA", "FAY", "FINN", "FLO", "GIL", "GUS",
    "HAL", "HANK", "HAZEL", "IDA", "IGGY", "IKE", "IVY", "JADE", "JAX", "JUNE", "JUNO", "KAI", "KIT", "LARS", "LEO", "LOU",
    "LUNA", "MABEL", "MAE", "MARS", "MAX", "MILO", "MOE", "MOSS", "NED", "NELL", "NOVA", "OLLIE", "OPAL", "OTIS", "OZ", "PAM",
    "PEARL", "PIXEL", "POPPY", "QUINN", "RAY", "REX", "RHODA", "ROSA", "ROY", "RUBY", "RUFUS", "SAL", "SID", "SKY", "STAN", "SUE",
    "SUNNY", "TAD", "TESS", "TOBY", "TREE", "TRIX", "UMA", "VERN", "VI", "WALT", "WANDA", "WES", "WILLA", "WYNN", "YARA", "ZED",
    "ZELDA", "ZIGGY", "BARRY", "CLOUD", "ACE", "BOMB", "MISSY", "JUNIPER", "GOTTCHO", "WHISTLER", "SUNMAN", "BUSTER", "DOLLY", "FERN", "GRETA", "HUGO",
    "IRMA", "JASPER", "KENNY", "LOIS", "MERV", "NORMA", "OSCAR", "PERCY", "RITA", "SYLVIA", "TED", "VELMA", "WILBUR", "YURI", "ZORA", "AGNES" };
static const char *const oldNm[16] = { "AGNES", "MABEL", "EDNA", "EARL", "WALT", "IRMA", "MERV", "NORMA", "PERCY", "WILBUR", "VELMA", "SYLVIA", "HAZEL", "OTIS", "ETTA", "GRETA" };
static int name_of(u32 seed) { return (int)(((seed * 2654435761u) >> 9) & 127); }
static int old_name(int i);
const char *pop_first(int p, char *out) {
    if (pop_custom_look(p, out, NULL)) return out;
    int i = name_of(pop_per[p].seed);
    if (!old_name(i) && (pop_per[p].seed >> 20 & 1)) look_first_gen(pop_per[p].seed, out);
    else strcpy(out, fNm[i]);
    return out;
}
static u32 old_mask[4];   // which of the names are the old-fashioned ones (an elder is mostly given one)
static int old_name(int i) {
    if (!old_mask[0] && !old_mask[1] && !old_mask[2] && !old_mask[3])
        for (int k = 0; k < 128; k++) for (int j = 0; j < 16; j++) if (!strcmp(fNm[k], oldNm[j])) old_mask[k >> 5] |= 1u << (k & 31);
    return (old_mask[i >> 5] >> (i & 31)) & 1;
}
const char *pop_surname(int f, char *out) { look_last_gen(pop_fam[f].sur, out); return out; }   // (from the family's number alone: thousands of different surnames)
static const char *const kindNm[HK_N] = { "SINGLE", "OLD TIMER", "COUPLE", "RETIRED COUPLE", "ROOMMATES", "YOUNG FAMILY", "BIG FAMILY", "SINGLE PARENT", "THREE GENERATIONS" };
const char *pop_kind_name(int k) { return kindNm[k % HK_N]; }
#define NTRAIT 16
static const char *const traitNm[NTRAIT] = { "CHEERFUL", "GRUMPY", "LAZY", "ACTIVE", "CREATIVE", "GEEK", "ROMANTIC", "FOODIE", "LONER", "OUTGOING",
                                             "NEAT", "SLOB", "GOOFBALL", "BOOKWORM", "MUSIC LOVER", "FAMILY-ORIENTED" };
const char *pop_trait_name(int t) { return traitNm[t % NTRAIT]; }
int pop_stage_of(int p) { return pop_per[p].stage; }

// ---- making them ----
static int is_work(int lot) { return lot == LOT_OFFICE || lot == LOT_TOWER || lot == LOT_HOTEL || lot == LOT_SHOP || lot == LOT_DINER || lot == LOT_GYM || lot == LOT_INN || lot == LOT_POOL || lot == LOT_SCHOOL || lot == LOT_ARCADE || lot >= LOT_CAFE; }
static int find_place(int set, int want_lot, int any_work) {   // a place of that kind in the town (-1: none)
    if (set >= 64 || !set_pn[set]) return -1;
    int n = set_pn[set], k0 = prn(n);
    for (int k = 0; k < n; k++) { int i = set_p0[set] + (k0 + k) % n; int l = pop_place[i].lot;
        if (any_work ? is_work(l) : l == want_lot) return i; }
    return -1;
}
static u8 regen_p[(PER_MAX + 7) / 8], chg_p[(PER_MAX + 7) / 8], regen_f[(NFAM + 7) / 8]; static int gen_done;   // (for the save: who was made anew since the world began, whose days changed, which households were replaced)
static void mark(u8 *a, int i) { a[i >> 3] |= (u8)(1 << (i & 7)); }
static int nfam_of;   // (the households made so far: while the world is made, the last one is still filling)
int pop_fam_of(int p) {   // a household's people sit together in pop_per, in household order: the last household starting at or before p
    int lo = 0, hi = (gen_done ? nfam : nfam_of) - 1;
    while (lo < hi) { int m = (lo + hi + 1) / 2; if (pop_fam[m].first <= p) lo = m; else hi = m - 1; }
    return lo;
}
static inline int shift_of(const Per *q) { return (int)((q->seed * 2654435761u) >> 24); }   // the work shift: late or early, and the days off
static void days_of(Per *q, int f) {   // what they do with their days at this stage of life: school, a job, retired; in a lot, or out
    const Fam *fm = &pop_fam[f]; int stage = q->stage;
    q->job = 0xFFFF; q->flags &= (u8)~PF_HOMEBODY; if (gen_done) mark(chg_p, (int)(q - pop_per));
    if (stage == AG_ADULT && prn(100) < 86) { int pl = find_place(fm->set, 0, 1); if (pl >= 0) q->job = (u16)pl; }
    else if (stage == AG_ELDER && prn(100) < 15) { int pl = find_place(fm->set, 0, 1); if (pl >= 0) q->job = (u16)pl; }
    else if (stage == AG_CHILD || stage == AG_TEEN) { int pl = find_place(fm->set, LOT_SCHOOL, 0); if (pl >= 0) q->job = (u16)pl; }
    if (stage == AG_BABY || (stage == AG_ELDER && prn(100) < 50) || (stage == AG_ADULT && q->job == 0xFFFF && prn(2))) q->flags |= PF_HOMEBODY;
    if (q->trait == 8 && prn(2)) q->flags |= PF_HOMEBODY;               // a loner, mostly in
}
static void forget_tenant(int pid);
static void set_person(Per *q, int f, int stage, int newborn) {   // somebody new: who they are from the dice, how far into this stage of life
    if (gen_done) {
        int pid = (int)(q - pop_per);
        forget_tenant(pid);
        mark(regen_p, pid);
    }
    q->seed = pr(); q->stage = (u8)stage; q->trait = (u8)prn(NTRAIT); q->flags = 0; q->slot = 255;
    q->rel = 0; q->rom = 0; q->hp = 100; q->met = 0; (void)pr();   // (the dice for the old shift byte: the world comes out the same)
    if (stage == AG_ELDER && prn(16) < 10) for (int t = 0; t < 64 && !old_name(name_of(q->seed)); t++) q->seed = pr();   // (mostly an old-fashioned name)
    days_of(q, f);
    if (!newborn) q->flags |= (u8)(MIN(63, prn(MAX(1, sim_stage_len(stage)))) << 2);   // (nobody in town is all the same age)
}
static void add_person(int f, int stage) {
    if (pop_nper >= pop_percap) return;
    set_person(&pop_per[pop_nper++], f, stage, 0);
    pop_fam[f].n++;
}
static int kid_stage(void) { return prn(100) < 40 ? AG_TEEN : AG_CHILD; }
static void make_members(int f) {
    Fam *fm = &pop_fam[f]; fm->first = (u16)pop_nper; fm->n = 0; nfam_of = f + 1;
    switch (fm->kind) {
        case HK_SINGLE: add_person(f, AG_ADULT); break;
        case HK_OLDTIMER: add_person(f, AG_ELDER); break;
        case HK_COUPLE: add_person(f, AG_ADULT); add_person(f, AG_ADULT); break;
        case HK_RETIRED: add_person(f, AG_ELDER); add_person(f, AG_ELDER); break;
        case HK_ROOMMATES: { int n = 2 + (prn(3) == 0); for (int i = 0; i < n; i++) add_person(f, AG_ADULT); break; }
        case HK_YOUNGFAM: add_person(f, AG_ADULT); add_person(f, AG_ADULT); if (prn(3) == 0) add_person(f, AG_BABY); { int n = 1 + prn(2); for (int i = 0; i < n; i++) add_person(f, AG_CHILD); } break;
        case HK_BIGFAM: { add_person(f, AG_ADULT); add_person(f, AG_ADULT); int n = 3 + prn(2); for (int i = 0; i < n; i++) add_person(f, kid_stage()); break; }
        case HK_SINGLEPARENT: { add_person(f, AG_ADULT); int n = 1 + prn(2); for (int i = 0; i < n; i++) add_person(f, kid_stage()); break; }
        default: add_person(f, AG_ELDER); add_person(f, AG_ADULT); add_person(f, AG_ADULT); { int n = 1 + prn(2); for (int i = 0; i < n; i++) add_person(f, AG_CHILD); } break;
    }
}
int pop_people = 3, pop_famsize = 1;
static int kind_for(int lot) {                     // who lives in a home like that
    static const u8 small[] = { HK_SINGLE, 30, HK_OLDTIMER, 22, HK_COUPLE, 26, HK_RETIRED, 14, HK_ROOMMATES, 8, 0, 0 };
    static const u8 town[] = { HK_SINGLE, 22, HK_OLDTIMER, 8, HK_COUPLE, 22, HK_ROOMMATES, 18, HK_SINGLEPARENT, 16, HK_YOUNGFAM, 14, 0, 0 };
    static const u8 big[] = { HK_SINGLE, 8, HK_OLDTIMER, 6, HK_COUPLE, 14, HK_RETIRED, 8, HK_ROOMMATES, 12, HK_YOUNGFAM, 20, HK_BIGFAM, 12, HK_SINGLEPARENT, 10, HK_THREEGEN, 10, 0, 0 };
    const u8 *t = lot == LOT_COTTAGE ? small : (lot == LOT_TOWN || lot == LOT_APART) ? town : big;
    int v = prn(100);
    if (pop_famsize == 0) v = v * 55 / 100; else if (pop_famsize == 2) v = 45 + v * 55 / 100; else if (pop_famsize == 3) v = 72 + v * 28 / 100;   // (SMALL: singles and couples first in each list; BIG: the families at its end)
    for (; t[1]; t += 2) { if (v < t[1]) return t[0]; v -= t[1]; }
    return HK_COUPLE;
}
typedef struct { u16 bx, by; u8 unit, set, lot, pad; } Unit;
static int unit_key(const Unit *u) { return u->by * 2048 * 4 + u->bx * 4 + u->unit; }
void pop_new(u32 seed, void *scratch, u32 scratch_bytes) {
    pop_arrays();
    prs = seed ^ 0xC0FFEE11u; if (!prs) prs = 1;
    pop_nper = 0; pop_nplace = 0; nfam = 0; gen_done = 0; memset(regen_p, 0, sizeof regen_p); memset(chg_p, 0, sizeof chg_p); memset(regen_f, 0, sizeof regen_f);
    memset(set_pn, 0, sizeof set_pn);
    Unit *U = (Unit *)scratch; int maxu = (int)(scratch_bytes / sizeof(Unit)), nu = 0;
    // every home and every place in every town
    for (int si = 0; si < bm_nset() && si < 64; si++) {
        const Settle *s = bm_set(si);
        set_p0[si] = (u16)pop_nplace;
        for (int by = s->y - s->r; by <= s->y + s->r; by++) for (int bx = s->x - s->r; bx <= s->x + s->r; bx++) {
            BInfo b; bm_block(bx, by, &b);
            if (b.set != si) continue;
            if (bm_is_place(b.lot) && pop_nplace < PLACE_MAX) { Place *p = &pop_place[pop_nplace++]; p->bx = (u16)bx; p->by = (u16)by; p->lot = b.lot; p->set = (u8)si; }
            for (int u = 0; u < bm_units(&b) && nu < maxu; u++) { Unit *x = &U[nu++]; x->bx = (u16)bx; x->by = (u16)by; x->unit = (u8)u; x->set = (u8)si; x->lot = b.lot; }
        }
        set_pn[si] = (u16)(pop_nplace - set_p0[si]);
    }
    // which homes are lived in: a shuffle, the first 874 (the rest stand empty)
    for (int i = nu - 1; i > 0; i--) { int j = prn(i + 1); Unit t = U[i]; U[i] = U[j]; U[j] = t; }
    {   // (a third of the capital's houses go to the back of the line: there are homes for sale for a new family to pick from)
        int i = 0, j = nu - 1;
        while (i < j) { const Unit *u = &U[i];
            int defer = bm_gen >= 3 && u->set == bm_capital() && (u->lot == LOT_HOUSE || u->lot == LOT_COTTAGE || u->lot == LOT_TWO) && bm_hash(u->bx, u->by, seed ^ 0x5A1Eu) % 100u < 35;
            if (defer) { Unit t = U[i]; U[i] = U[j]; U[j] = t; j--; } else i++; }
    }
    int nf = MIN(nu, pop_households(pop_people));   // PEOPLE: households (see pop_households)
    memset(pop_fam, 0, sizeof(Fam) * pop_famcap);
    for (int gap = nf / 2; gap > 0; gap /= 2) for (int i = gap; i < nf; i++) {   // in block order, so a home's household is found by a search
        Unit t = U[i]; int j = i; while (j >= gap && unit_key(&U[j - gap]) > unit_key(&t)) { U[j] = U[j - gap]; j -= gap; } U[j] = t; }
    for (int f = 0; f < nf; f++) {
        Fam *fm = &pop_fam[f]; fm->bx = U[f].bx; fm->by = U[f].by; fm->unit = U[f].unit; fm->set = U[f].set;
        fm->kind = (u8)kind_for(U[f].lot); fm->sur = (u16)pr();
        make_members(f);
    }
    nfam = nf; gen_done = 1; ncust = 0; pop_kn_n = 0;
}
int pop_family_at(int bx, int by, int unit) {
    int key = by * 2048 * 4 + bx * 4 + unit, lo = 0, hi = nfam - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; const Fam *f = &pop_fam[m]; int k = f->by * 2048 * 4 + f->bx * 4 + f->unit;
        if (k == key) return m; if (k < key) lo = m + 1; else hi = m - 1; }
    return -1;
}
void pop_family_kinds(int f, u8 *adults, u8 *kids, u8 *teens, u8 *elders, u8 *couple) {
    const Fam *fm = &pop_fam[f]; *adults = *kids = *teens = *elders = 0;
    for (int i = 0; i < fm->n; i++) { if (pop_per[fm->first + i].flags & PF_GONE) continue; int st = pop_per[fm->first + i].stage;
        if (st == AG_ADULT) (*adults)++; else if (st == AG_ELDER) (*elders)++; else if (st == AG_TEEN) (*teens)++; else (*kids)++; }
    *couple = fm->kind == HK_COUPLE || fm->kind == HK_RETIRED || fm->kind == HK_YOUNGFAM || fm->kind == HK_BIGFAM || fm->kind == HK_THREEGEN;
}

// ---- the day: where everyone is ----
s8 pop_offset(int p) { return (s8)((int)((pop_per[p].seed >> 20) % 61u) - 30); }
static int work_hours(int p, int day, int *a, int *b) {     // today's shift at their job (0: a day off)
    const Per *q = &pop_per[p]; if (q->job == 0xFFFF) return 0;
    int lot = pop_place[q->job].lot, sh = shift_of(q), late = sh & 1, d = day;
    int off1 = (sh >> 1) % 7u, off2 = (off1 + 1 + ((sh >> 4) & 1)) % 7;
    switch (lot) {
        case LOT_OFFICE: case LOT_TOWER: case LOT_SCHOOL: if (d >= 5) return 0; *a = lot == LOT_SCHOOL ? 480 : 540; *b = lot == LOT_SCHOOL ? 960 : 1020; return 1;
        case LOT_ARCADE: if (d == off1) return 0; *a = 840; *b = 1380; return 1;
        case LOT_POOL: if (d == off1) return 0; *a = 600; *b = 1080; return 1;
        case LOT_INN: case LOT_HOTEL: case LOT_CLINIC: if (d == off1 || d == off2) return 0; *a = late ? 900 : 420; *b = late ? 1380 : 900; return 1;
        case LOT_BAR: if (d == off1 || d == off2) return 0; *a = 960; *b = 1440; return 1;
        case LOT_CINEMA: if (d == off1) return 0; *a = 780; *b = 1380; return 1;
        case LOT_LIBRARY: case LOT_GALLERY: if (d == off1 || d == off2) return 0; *a = 540; *b = 1050; return 1;
        default: if (d == off1 || d == off2) return 0; *a = late ? 840 : 360; *b = late ? 1320 : 840; if (lot == LOT_SHOP) { *a += 120; *b = MIN(*b + 60, 1320); } return 1;
    }
}
static int leisure(int p, int f, int day, int slot, int offset, int *place) {   // out for a couple of hours: somewhere fun in their town (-1: they stay in)
    const Per *q = &pop_per[p];
    u32 h = bm_hash((int)q->seed & 0x7FFF, day * 16 + slot, q->seed);
    int base = q->stage == AG_ELDER ? 30 : q->stage == AG_ADULT ? 40 : 60;
    int chance=neighborhood_leisure_chance(q->trait,base,day>=5,q->flags&PF_HOMEBODY);
    if ((int)(h % 100u) >= chance) return 0;
    const Fam *fm = &pop_fam[f < 0 ? pop_fam_of(p) : f];
    int set = fm->set; if (set >= 64 || !set_pn[set]) return 0;
    // A familiar local destination remains a plausible choice throughout
    // its two-hour outing slot. Consider at most ten candidates, as before.
    int best=-1,score=-32767,n=set_pn[set],start=(int)((h>>8)%n);
    unsigned dice=h^0x9e3779b9u;
    int samples=MIN(10,n),index=start,stride=n/samples,remainder=n%samples,phase=0;
    // The personal routine is staggered, but venue doors follow the world clock.
    int opens=MAX(0,slot*120-offset),closes=MIN(1439,slot*120+119-offset);
    for(int t=0;t<samples;t++){
        dice=dice*1664525u+1013904223u;
        int i=set_p0[set]+index,l=pop_place[i].lot;
        /* Exactly (start + floor(t*n/samples)) modulo n, without per-visit division. */
        index+=stride;phase+=remainder;
        if(phase>=samples){phase-=samples;index++;}
        if(index>=n)index-=n;
        int ok = q->stage <= AG_TEEN ? (l == LOT_PARK || l == LOT_SKATE || l == LOT_POOL || l == LOT_ARCADE || l == LOT_SQUARE || l == LOT_DINER || l == LOT_CAFE || l == LOT_CINEMA || l == LOT_LIBRARY)
               : q->stage == AG_ELDER ? (l == LOT_PARK || l == LOT_SQUARE || l == LOT_DINER || l == LOT_SHOP || l == LOT_INN || l == LOT_CAFE || l == LOT_LIBRARY || l == LOT_GALLERY || l == LOT_RESTAURANT || l == LOT_CINEMA)
               : neighborhood_adult_leisure(l);
        if(!ok||!neighborhood_open(l,opens)||!neighborhood_open(l,closes))continue;
        int dist=ABS(pop_place[i].bx-fm->bx)+ABS(pop_place[i].by-fm->by);
        int v=neighborhood_score(q->trait,l,dist,dice>>24);
        if(v>score){score=v;best=i;}
    }
    if(best>=0){*place=best;return 1;}
    return 0;
}
static int where_f(int p, int f, int *place) {   // (f: their household when the caller knows it, else -1)
    const Per *q = &pop_per[p]; *place = -1;
    int offset=pop_offset(p),m=clock_min+offset,day=clock_day;
    if(m<0){m+=1440;day=(day+6)%7;}
    if(m>=1440){m-=1440;day=(day+1)%7;}
    int st = q->stage, sleep = st <= AG_CHILD ? (m >= 1230 || m < 420) : st == AG_ELDER ? (m >= 1290 || m < 390) : st == AG_TEEN ? (m >= 1380 || m < 420) : (m >= 1350 || m < 400);
    int a, b;
    // A scheduled shift takes precedence over ordinary bedtime. In particular,
    // late venue staff must not vanish before closing, even across midnight.
    int workday=st>=AG_ADULT&&m>=360&&work_hours(p,day,&a,&b);
    if (workday && m >= a && m < b) { *place = q->job; return AT_WORK; }
    if (sleep) return AT_SLEEP;
    if (st == AG_BABY) return AT_HOME;
    if ((st == AG_CHILD || st == AG_TEEN) && q->job != 0xFFFF && day < 5 && m >= 480 && m < 900) { *place = q->job; return AT_SCHOOL; }
    // A homebody has a smaller outing probability, not a permanent house arrest.
    int from = st <= AG_TEEN ? 600 : st == AG_ELDER ? 540 : 1020, to = st <= AG_TEEN ? 1170 : st == AG_ELDER ? 1020 : 1320;
    // Real shift days off (including weekdays), and residents without a job,
    // have daytime leisure. Workers still prioritize their assigned shift.
    if (!workday && st == AG_ADULT) from = 600;
    if (m >= from && m < to && leisure(p, f, day, m / 120, offset, place)) return AT_OUT;
    return AT_HOME;
}
int pop_where(int p, int *place) { return where_f(p, -1, place); }
int pop_want(int p) { int pl, w = pop_where(p, &pl); return w == AT_SLEEP ? 2 : w == AT_HOME ? 1 : 0; }
int pop_count_where(int at) { int n = 0, pl; for (int p = 0; p < pop_nper; p++) if (!(pop_per[p].flags & PF_GONE) && pop_where(p, &pl) == at) n++; return n; }
void pop_counts_where(int counts[5]) {
    for (int at = 0; at < 5; at++) counts[at] = 0;
    for (int p = 0; p < pop_nper; p++) if (!(pop_per[p].flags & PF_GONE)) {
        int place; counts[pop_where(p, &place)]++;
    }
}

static const char *job_title(int lot, int late) {
    switch (lot) {
        case LOT_OFFICE: case LOT_TOWER: return late ? "MANAGER" : "OFFICE WORKER"; case LOT_HOTEL: return late ? "CONCIERGE" : "HOUSEKEEPER"; case LOT_SHOP: return "SHOP CLERK"; case LOT_DINER: return late ? "WAITER" : "COOK";
        case LOT_GYM: return "TRAINER"; case LOT_INN: return "INNKEEPER"; case LOT_POOL: return "LIFEGUARD"; case LOT_SCHOOL: return "TEACHER";
        case LOT_ARCADE: return "ARCADE ATTENDANT"; case LOT_CAFE: return "BARISTA"; case LOT_BAR: return "BARTENDER"; case LOT_CINEMA: return "USHER";
        case LOT_SALON: return "STYLIST"; case LOT_RESTAURANT: return late ? "WAITER" : "CHEF"; case LOT_CLINIC: return late ? "DOCTOR" : "NURSE";
        case LOT_SPACE: return "ENGINEER"; case LOT_OBS: return "ASTRONOMER"; case LOT_LIBRARY: return "LIBRARIAN"; case LOT_SPA: return "THERAPIST"; case LOT_GALLERY: return "CURATOR"; case LOT_GAS: return "PUMP ATTENDANT"; case LOT_CONV: return "NIGHT CLERK"; default: return "WORKER";
    }
}
const char *pop_job_name(int p, char *out) {
    const Per *q = &pop_per[p]; char nm[64];
    if (q->stage == AG_BABY) { strcpy(out, "BABY"); return out; }
    if (q->stage <= AG_TEEN) { if (q->job != 0xFFFF) { const Place *pl = &pop_place[q->job]; snprintf(out,48, "STUDENT, %s", bm_place_name(pl->lot, bm_hash(pl->bx, pl->by, bm_seed() ^ 0xB10Cu), nm)); } else strcpy(out, "STUDENT"); return out; }
    if (q->job == 0xFFFF) { strcpy(out, q->stage == AG_ELDER ? "RETIRED" : (q->seed & 1) ? "BETWEEN JOBS" : "STAYS AT HOME"); return out; }
    const Place *pl = &pop_place[q->job];
    snprintf(out,48, "%s, %s", job_title(pl->lot, shift_of(q) & 1), bm_place_name(pl->lot, bm_hash(pl->bx, pl->by, bm_seed() ^ 0xB10Cu), nm));
    return out;
}
const char *pop_doing(int p, char *out) {
    if (pop_per[p].flags & PF_GONE) { strcpy(out, pop_per[p].hp ? "MOVED AWAY" : "PASSED AWAY"); return out; }
    int pl, w = pop_where(p, &pl); char nm[64];
    switch (w) {
        case AT_SLEEP: strcpy(out, "ASLEEP AT HOME"); break;
        case AT_HOME: strcpy(out, "AT HOME"); break;
        case AT_WORK: snprintf(out,48, "AT WORK: %s", bm_place_name(pop_place[pl].lot, bm_hash(pop_place[pl].bx, pop_place[pl].by, bm_seed() ^ 0xB10Cu), nm)); break;
        case AT_SCHOOL: snprintf(out,48, "AT SCHOOL: %s", bm_place_name(pop_place[pl].lot, bm_hash(pop_place[pl].bx, pop_place[pl].by, bm_seed() ^ 0xB10Cu), nm)); break;
        default: snprintf(out,48, "OUT AT %s", bm_place_name(pop_place[pl].lot, bm_hash(pop_place[pl].bx, pop_place[pl].by, bm_seed() ^ 0xB10Cu), nm)); break;
    }
    return out;
}

// ---- bringing them to life around you ----
int dbg_take_ok, dbg_take_fail, dbg_in;
#define KN_MAX 128
enum { CONTACT_DAYS_MAX = 49 }; // 50 nonzero tags fit beside the five life stages.
static u16 kn_pid[KN_MAX]; static u8 kn_unseen[KN_MAX]; int pop_kn_n;   // WHO KNOWS YOU: the list (the strongest feelings, if more), and the days since each was last seen
#if defined(AUTO_CITY) || defined(CIT_PROBE)
int dbg_kn[4];   // (test readouts: calls made, steps of drift, the list's size at the last midnight)
#define KN_DBG(k, v) (dbg_kn[k] = (v))
#else
#define KN_DBG(k, v) ((void)0)
#endif
static void tick_one(int p, int f) {   // is this person in the map window (by the clock), and alive in it? Bring them in, or let them go
    Per *q = &pop_per[p];
    if (q->flags & PF_GONE) return;
    int place, at = where_f(p, f, &place), bx, by;
    const Fam *fm = &pop_fam[f];
    if (at <= AT_HOME) { bx = fm->bx; by = fm->by; } else { bx = pop_place[place].bx; by = pop_place[place].by; }
    int in = bx >= world_wbx && bx < world_wbx + 5 && by >= world_wby && by < world_wby + 5;
    if (in && at <= AT_HOME && world_home_find(ZONE_CITY, bx, by, fm->unit) < 0) in = 0;
    if (q->slot != 255) {
        int mp = citizens_place_of(q->slot);
        if (!in || (at <= AT_HOME) != (mp < 0) || (at > AT_HOME && mp != place)) citizens_release(q->slot);
    } else if (in) { if (citizens_take(p, at, at <= AT_HOME ? -1 : place) >= 0) dbg_take_ok++; else dbg_take_fail++; }
    if (in) dbg_in++;
}
void pop_tick(void) {
    if (world_zone != ZONE_CITY || world_wbx < 0 || !pop_nper) return;
    static int kc;                                   // the ones who know you first: 8 of them a frame (all 128 in 16 frames), wherever they are
    for (int k = 0; k < 8 && k < pop_kn_n; k++) { if (kc >= pop_kn_n) kc = 0; int p = kn_pid[kc++]; tick_one(p, pop_fam_of(p)); }
    static int cur, cf;                              // then 40 of everyone, in turn (their household walked along with them)
    if(cur>=pop_nper){cur=0;cf=0;} // A new, smaller world may replace the old population.
    for (int k = 0; k < 40; k++) {
        int p = cur++; if (cur >= pop_nper) cur = 0;
        if (p == 0 || cf >= nfam || pop_fam[cf].first > p) cf = pop_fam_of(p);
        while (cf + 1 < nfam && pop_fam[cf + 1].first <= p) cf++;
        tick_one(p, cf);
    }
}

// ---- WHO KNOWS YOU, off the map: the list, and a coarse clock for their lives (an hour, a day) ----
static int kn_find(int p) { for (int i = 0; i < pop_kn_n; i++) if (kn_pid[i] == p) return i; return -1; }
int pop_knows_you(int p) {
    const Per *q = &pop_per[p];
    if (q->met || q->rel || q->rom || pop_custom_look(p, 0, 0)) return 1;
    const Fam *fm = &pop_fam[pop_fam_of(p)];
    if (home_city && fm->bx == home_bx && fm->by == home_by) return 1;                                  // your block's neighbours
    if (!job_none && q->job != 0xFFFF && q->stage >= AG_ADULT && pop_place[q->job].bx == job_bx && pop_place[q->job].by == job_by) return 1;   // coworkers
    return 0;
}
void pop_know(int p) {
    if (p < 0 || p >= pop_nper || kn_find(p) >= 0) return;
    if (pop_kn_n < KN_MAX) { kn_pid[pop_kn_n] = (u16)p; kn_unseen[pop_kn_n++] = 0; return; }
    int w = -1, wv = 1 << 30;                        // (full: the one with the faintest feelings makes room, if the new one's are stronger)
    for (int i = 0; i < pop_kn_n; i++) {
        const Per *o = &pop_per[kn_pid[i]];
        int v = (o->flags & PF_GONE) ? -1 : ABS(o->rel) + o->rom;
        // A reload can change the iteration order. Break ties by resident.
        if (o->slot == 255 && (v < wv || (v == wv && kn_pid[i] < kn_pid[w]))) { wv = v; w = i; }
    }
    const Per *q = &pop_per[p];
    if (w >= 0 && ABS(q->rel) + q->rom >= wv) { kn_pid[w] = (u16)p; kn_unseen[w] = 0; }
}
void pop_seen(int p) { int i = kn_find(p); if (i >= 0) kn_unseen[i] = 0; }
void pop_known_rebuild(void) {
    pop_kn_n = 0;
    for (int p = 0; p < pop_nper; p++) { const Per *q = &pop_per[p]; if (!(q->flags & PF_GONE) && (q->met || q->rel || q->rom || pop_custom_look(p, 0, 0))) pop_know(p); }
}
int pop_call_friend(int text) {
    if (clock_min < 8 * 60 || clock_min >= 21 * 60) return 0;
    int best = -1, score = -1;
    for (int i = 0; i < pop_kn_n; i++) {
        int pid = kn_pid[i], pl;
        Per *q = &pop_per[pid];
        if ((q->flags & PF_GONE) || q->slot != 255 || q->stage < AG_CHILD || q->rel < 50 || !kn_unseen[i]) continue;
        int activity = pop_where(pid, &pl);
        if (activity != AT_HOME && activity != AT_OUT) continue;
        int v = (int)kn_unseen[i] * 128 + q->rel;
        if (v > score || (v == score && pid < kn_pid[best])) { best = i; score = v; }
    }
    if (best < 0) return 0;
    int pid = kn_pid[best]; Per *q = &pop_per[pid];
    q->rel = (s8)MIN(100, q->rel + (text ? 1 : 3)); kn_unseen[best] = 0;
    char name[24], note[32]; pop_first(pid, name);
    snprintf(note, sizeof note, text ? "TEXTED %.12s: HI!" : "CAUGHT UP WITH %.12s", name);
    sim_note(note);
    return 1;
}
void pop_hour(void) {   // an hour of their lives: someone who knows you, not seen for a couple of days, may ring (a call every three hours at most)
    static int kc, quiet;
    if (quiet > 0) { quiet--; return; }
    if (!pop_kn_n || clock_min < 8 * 60 || clock_min > 22 * 60 || (sims[player].action == ACT_SLEEP || sims[player].action == ACT_WORK)) return;
    for (int t = 0; t < 16 && t < pop_kn_n; t++) {
        if (kc >= pop_kn_n) kc = 0;
        int i = kc++, p = kn_pid[i]; Per *q = &pop_per[p];
        if ((q->flags & PF_GONE) || q->slot != 255 || q->stage < AG_TEEN || q->rel < 40 || kn_unseen[i] < 2) continue;
        int pl, activity = pop_where(p, &pl);
        if ((activity != AT_HOME && activity != AT_OUT) || look_rand() % 24) continue;
        char nm[24], b[48]; pop_first(p, nm);
        snprintf(b, sizeof b, q->rom >= 50 ? "%s CALLED: MISSES YOU" : q->rel >= 75 ? "%s CALLED FOR A LONG CHAT" : "%s CALLED TO CATCH UP", nm); sim_note(b);
        q->rel = (s8)MIN(100, q->rel + 2); kn_unseen[i] = 0; KN_DBG(0, dbg_kn[0] + 1); quiet = 2;
        Sim *s = &sims[player]; s->need[N_SOCIAL] = MIN(100 << 10, s->need[N_SOCIAL] + (10 << 10));
        break;
    }
}
static void known_midnight(void) {   // a day: the gone come off the list; those not seen for days drift (friends apart, grudges cool), never to strangers
    int n = 0;
    for (int i = 0; i < pop_kn_n; i++) {
        Per *q = &pop_per[kn_pid[i]]; if (q->flags & PF_GONE) continue;
        u8 un = kn_unseen[i]; if (un < CONTACT_DAYS_MAX) un++;
        if (q->slot == 255 && un >= 3) { if (q->rel > 1) q->rel--; else if (q->rel < -1) q->rel++; if (un >= 5 && q->rom > 1) q->rom--; KN_DBG(1, dbg_kn[1] + 1); }
        kn_pid[n] = kn_pid[i]; kn_unseen[n++] = un;
    }
    pop_kn_n = n; KN_DBG(2, n);
}

// ---- growing up, all over SAN BOREAS: once a day at midnight, the same life stages as your own household ----
int pop_aging = 1;
int pop_alive(int f) { const Fam *fm = &pop_fam[f]; int n = 0; for (int i = 0; i < fm->n; i++) if (!(pop_per[fm->first + i].flags & PF_GONE)) n++; return n; }
void pop_midnight(void) {
    known_midnight();
    if (!pop_aging || !aging || !pop_nper) return;
    for (int p = 0; p < pop_nper; p++) {   // a day older: a birthday at the end of each stage, and at the end of a long life, goodbye
        Per *q = &pop_per[p]; if (q->flags & PF_GONE) continue;
        int d = (q->flags >> 2) + 1, L = sim_stage_len(q->stage);
        if (!L) continue;
        if (d < L || (q->stage == AG_ELDER && (!old_age || d == L))) { q->flags = (u8)((q->flags & 3) | (MIN(d, 63) << 2)); continue; }
        if (q->slot != 255) citizens_release(q->slot);                   // (out in the world right now: back in, as they are now)
        if (q->stage == AG_ELDER) { q->flags |= PF_GONE; q->hp = 0; continue; }   // (passed away, at home)
        q->stage++; q->flags &= 3;
        if (q->stage == AG_ADULT && prn(2)) {                             // grown up: half of them leave home (if there are grown-ups enough there)
            const Fam *fm = &pop_fam[pop_fam_of(p)]; int ad = 0;
            for (int i = 0; i < fm->n; i++) { const Per *o = &pop_per[fm->first + i]; if (o != q && !(o->flags & PF_GONE) && o->stage == AG_ADULT) ad++; }
            if (ad >= 2) { q->flags |= PF_GONE; continue; }
        }
        if (q->stage != AG_TEEN) days_of(q, pop_fam_of(p));                              // school, a first job, retirement (a teen stays at the same school)
    }
    for (int f = 0; f < nfam; f++) {
        Fam *fm = &pop_fam[f]; int alive = 0, adults = 0, gone = -1;
        for (int i = 0; i < fm->n; i++) { const Per *q = &pop_per[fm->first + i];
            if (q->flags & PF_GONE) { if (gone < 0 && q->slot == 255) gone = fm->first + i; continue; }
            alive++; if (q->stage == AG_ADULT) adults++; }
        if (!alive && gone >= 0 && !prn(4)) {   // an empty home: before long, a new household moves in (in the old one's places)
            static const u8 kk[4] = { HK_SINGLE, HK_COUPLE, HK_YOUNGFAM, HK_BIGFAM };
            fm->kind = kk[MIN(fm->n, 4) - 1]; fm->sur = (u16)pr(); mark(regen_f, f);
            for (int i = 0; i < fm->n; i++) { Per *q = &pop_per[fm->first + i]; if (q->slot != 255) continue;
                set_person(q, f, i < 2 ? AG_ADULT : prn(3) ? AG_CHILD : AG_BABY, 0); }
            continue;
        }
        if (adults >= 2 && gone >= 0 && fm->kind != HK_ROOMMATES && !prn(12)) set_person(&pop_per[gone], f, AG_BABY, 1);   // a baby!
    }
}

// ---- the memory card (save.c): the world is made again from its seed, so only what changed since is kept ----
extern u16 bfs_q[];   // (sim.c: scratch, free here)
static int bit(const u8 *a, int i) { return (a[i >> 3] >> (i & 7)) & 1; }
enum { PL_STAGE, PL_FLAGS, PL_REL, PL_ROM, PL_HP };   // (the save keeps each of these as a row of bytes, one a person)
static int pl_get(const Per *q, int k) { return k == PL_STAGE ? q->stage : k == PL_FLAGS ? q->flags : k == PL_REL ? (u8)q->rel : k == PL_ROM ? (u8)q->rom : q->hp | q->met << 7; }   // (met rides in hp's top bit: older saves read as not met)
static void pl_set(Per *q, int k, int v) { if (k == PL_STAGE) q->stage = (u8)(v % 5); else if (k == PL_FLAGS) q->flags = (u8)v; else if (k == PL_REL) q->rel = (s8)v; else if (k == PL_ROM) q->rom = (s8)v; else { q->hp = (u8)(v & 127); q->met = (u8)(v >> 7 & 1); } }
// Existing readers take the stage byte modulo five. Use the quotient for
// roster membership and days apart. Zero is the original stage-only row.
// Keep the compressed row in its original place, before the other planes.
static void plane(int k, int n) {
    u8 *t = (u8 *)bfs_q;
    for (int i = 0; i < n; i++) t[i] = (u8)pl_get(&pop_per[i], k);
    if (k == PL_STAGE) for (int i = 0; i < pop_kn_n; i++) {
        int p = kn_pid[i];
        if (p < n && !(pop_per[p].flags & PF_GONE))
            t[p] += 5 * (1 + kn_unseen[i]);
    }
    sv_rle(t, n);
}
static void unplane(int k, int n) {
    // Keep the stage row until custom residents have been restored. Both
    // rows together use at most 10,400 bytes of the idle 32 KiB route queue.
    u8 *t = (u8 *)bfs_q + (k == PL_STAGE ? PER_MAX : 0);
    ld_rle(t, n);
    for (int i = 0; i < n; i++) pl_set(&pop_per[i], k, t[i]);
}
static void restore_contacts(int n) {
    const u8 *row = (const u8 *)bfs_q + PER_MAX;
    pop_kn_n = 0;
    if (save_ver >= 57) for (int p = 0; p < n; p++) {
        int tag = row[p] / 5;
        if (!tag) continue;
        const Per *q = &pop_per[p];
        if (tag > CONTACT_DAYS_MAX + 1 || pop_kn_n == KN_MAX ||
            (q->flags & PF_GONE) || !(q->met || q->rel || q->rom || pop_custom_look(p,0,0))) {
            pop_known_rebuild();
            return;
        }
        kn_pid[pop_kn_n] = (u16)p;
        kn_unseen[pop_kn_n++] = (u8)(tag - 1);
    }
    if (!pop_kn_n) pop_known_rebuild();
}
__attribute__((optimize("Os"))) void pop_save(void) {
    citizens_sync_relationships();
    int n = pop_nper;
    sv_u32(prs); sv_u16(n); sv_u16(nfam);   // (version 40: the households, so a world saved on 8 MB with more of them is not misread on 2 MB)
    plane(PL_STAGE, n); plane(PL_FLAGS, n); plane(PL_REL, n); plane(PL_ROM, n); plane(PL_HP, n);
    sv_rle(regen_p, (n + 7) / 8); sv_rle(chg_p, (n + 7) / 8); sv_rle(regen_f, (nfam + 7) / 8);
    for (int i = 0; i < n; i++) if (bit(regen_p, i)) { sv_u32(pop_per[i].seed); sv_u8(pop_per[i].trait); sv_u8(shift_of(&pop_per[i])); }
    for (int i = 0; i < n; i++) if (bit(regen_p, i) || bit(chg_p, i)) sv_u16(pop_per[i].job);
    for (int f = 0; f < nfam; f++) if (bit(regen_f, f)) { sv_u8(pop_fam[f].kind); sv_u16(pop_fam[f].sur); }
    pop_custom_save();   // (version 13: the Bores who moved out)
}
__attribute__((optimize("Os"))) void pop_load(void) {   // (after pop_new from the same seed)
    prs = ld_u32(); int n = ld_u16(); if (n != pop_nper) n = MIN(n, pop_nper);
    if (save_ver >= 40 && ld_u16() != (u16)nfam) { ld_fail(); return; }   // (made for a machine with more or fewer homes: it cannot be read here)
    unplane(PL_STAGE, n); unplane(PL_FLAGS, n); unplane(PL_REL, n); unplane(PL_ROM, n); unplane(PL_HP, n);
    ld_rle(regen_p, (n + 7) / 8); ld_rle(chg_p, (n + 7) / 8); ld_rle(regen_f, (nfam + 7) / 8);
    for (int i = 0; i < n; i++) if (bit(regen_p, i)) { pop_per[i].seed = ld_u32(); pop_per[i].trait = (u8)(ld_u8() & 31); (void)ld_u8(); }   // (the shift byte: worked out from the seed now)
    for (int i = 0; i < n; i++) if (bit(regen_p, i) || bit(chg_p, i)) pop_per[i].job = (u16)ld_u16();
    for (int f = 0; f < nfam; f++) if (bit(regen_f, f)) { pop_fam[f].kind = (u8)ld_u8(); pop_fam[f].sur = (u16)ld_u16(); }
    pop_custom_load();
    restore_contacts(n);
}

// ---- MOVED OUT (borrowed from BORE on the GBA): one of your household goes to live in a home of their own in SAN BOREAS. The
// household that lived there moves away; your Bore takes the first place in it, and keeps their own looks and names here
// (the town's people are otherwise made from their seed). Up to 8 are kept; the save keeps them (version 13). ----
#define NCUSTOM 8
typedef struct { u16 pid; char first[NAME_LEN], last[NAME_LEN]; u8 look[LK_COUNT]; } PopCustom;
static PopCustom cust[NCUSTOM];
// PIDs identify household places. A new tenant gets a different life.
static void forget_tenant(int pid) {
    int i = kn_find(pid);
    if (i >= 0) {
        --pop_kn_n;
        kn_pid[i] = kn_pid[pop_kn_n];
        kn_unseen[i] = kn_unseen[pop_kn_n];
    }
    for (i = 0; i < ncust; i++) if (cust[i].pid == pid) {
        --ncust;
        memmove(cust+i, cust+i+1, (ncust-i)*sizeof *cust);
        break;
    }
}
const u8 *pop_custom_look(int pid, char *first, char *last) {
    for (int i = 0; i < ncust; i++) if (cust[i].pid == pid) { if (first) strcpy(first, cust[i].first); if (last) strcpy(last, cust[i].last); return cust[i].look; }
    return 0;
}
int pop_move_out(const Bore *b, int near_bx, int near_by, int avoid_bx, int avoid_by, int rel) {   // the pid they are now (-1: no home)
    int best = -1, bd = 1 << 30;
    for (int f = 0; f < nfam; f++) {
        const Fam *fm = &pop_fam[f]; if (!fm->n) continue;
        if (fm->bx == avoid_bx && fm->by == avoid_by) continue;
        int busy = 0; for (int i = 0; i < fm->n; i++) { const Per *q = &pop_per[fm->first + i]; if (q->slot != 255 || pop_custom_look(fm->first + i, 0, 0)) busy = 1; }
        if (busy) continue;
        int d = ABS(fm->bx - near_bx) + ABS(fm->by - near_by); if (d < 2) continue;   // (not next door: a place of their own)
        if (d < bd) { bd = d; best = f; }
    }
    if (best < 0) return -1;
    Fam *fm = &pop_fam[best];
    for (int i = 1; i < fm->n; i++) { Per *q = &pop_per[fm->first + i]; q->flags |= PF_GONE; q->hp = 100; mark(chg_p, fm->first + i); }   // (the household that lived there moves away)
    Per *q = &pop_per[fm->first];
    set_person(q, best, b->stage, 0); q->rel = (s8)CLAMP(rel, -100, 100); q->flags &= 3;
    fm->kind = HK_SINGLE; mark(regen_f, best);
    int k = ncust < NCUSTOM ? ncust++ : 0;
    if (k == 0 && ncust == NCUSTOM) { memmove(&cust[0], &cust[1], sizeof cust[0] * (NCUSTOM - 1)); k = NCUSTOM - 1; }   // (full: the first to move out is forgotten)
    cust[k].pid = (u16)(fm->first); strcpy(cust[k].first, b->first); strcpy(cust[k].last, b->last); memcpy(cust[k].look, b->look, LK_COUNT);
    pop_know(fm->first);   // (one of yours: they know you)
    return fm->first;
}
void pop_custom_save(void) { sv_u8(ncust); for (int i = 0; i < ncust; i++) { sv_u16(cust[i].pid); sv_str(cust[i].first, NAME_LEN - 1); sv_str(cust[i].last, NAME_LEN - 1); sv_rle(cust[i].look, LK_COUNT); } }
void pop_custom_load(void) {
    ncust = 0; if (save_ver < 13) return;
    int n = ld_u8(); for (int i = 0; i < n; i++) { PopCustom t; t.pid = (u16)ld_u16(); ld_str(t.first, NAME_LEN - 1); ld_str(t.last, NAME_LEN - 1); ld_rle(t.look, LK_COUNT); if (ncust < NCUSTOM) cust[ncust++] = t; }
}

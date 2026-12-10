// DOG.OVL. The Pet Center and Create a Dog share a preview of the in-game model.
// The preview is a draft. Only a final adoption or Keep writes to the family pet.
#include "dog.h"
#include "gfx.h"
#include "ui.h"
#include "sim.h"
#include "wants.h"
#include "audio.h"
#include "ovl.h"
#include "items.h"
#include <psxgpu.h>
#include <psxpad.h>
#include <stdio.h>
#include <string.h>

enum { K_SLIDER, K_CHOICE, K_COLOUR, K_PIPS, K_NAME, K_DONE };
typedef struct { const char *label; u8 kind, id, n; const char *const *names; } Row;
static const char *const EARS[8] = { "FLOPPY", "POINTY", "ROUND", "LONG", "FOLDED", "BAT", "TINY", "NONE" };
static const char *const TAILS[7] = { "STRAIGHT", "CURLED", "BUSHY", "STUB", "WHIP", "FLUFFY", "UP" };
static const char *const FURS[4] = { "SHORT", "MEDIUM", "FLUFFY", "SHAGGY" };
static const char *const PATS[DOG_NPAT] = { "SOLID", "SPOTS", "EYE PATCH", "SADDLE", "SOCKS", "BELLY", "STRIPES", "TUXEDO", "MASK" };
static const char *const EYEC[8] = { "BROWN", "DARK", "BLUE", "GREEN", "TEAL", "GOLD", "AMBER", "BLACK" };
static const char *const EYES[6] = { "ROUND", "SLEEPY", "SPARKLE", "WINK", "SQUINT", "BIG" };
static const char *const OFFON[2] = { "OFF", "ON" };
static const char *const MOUTHS[4] = { "CLOSED", "TONGUE", "SMILE", "PANTING" };
static const char *const COLLARS[8] = { "NONE", "PLAIN", "BANDANA", "BOW TIE", "BELL", "SPIKES", "SCARF", "CHAIN" };
static const char *const HATS[8] = { "NONE", "CAP", "PARTY HAT", "CROWN", "BOW", "ANTLERS", "TOP HAT", "FLOWER" };
static const char *const GLASSES[4] = { "NONE", "ROUND", "SHADES", "MONOCLE" };
static const char *const OUTFITS[6] = { "NONE", "SWEATER", "CAPE", "VEST", "BACKPACK", "LIFE JACKET" };
static const char *const TRN[DOG_TR] = { "PLAYFUL", "LAZY", "LOYAL", "HUNGRY", "BRAVE" };
static const char *const NAMES[32] = { "BUDDY", "MAX", "BELLA", "ROCKY", "LUNA", "COOKIE", "DUKE", "PEPPER", "MOCHI", "BEAR", "NOODLE", "SCOUT", "WAFFLES", "TANK", "ZIGGY", "BISCUIT",
    "COCO", "OREO", "TOBY", "DAISY", "SADIE", "JACK", "PEANUT", "MILO", "ROXY", "BOLT", "FIFI", "GIZMO", "HANK", "PICKLES", "SPARKY", "BORE" };
#define DOG_TABS 5
static const Row R0[] = { { "BREED", K_CHOICE, DL_BREED, DOG_NBREED, dog_breed_name }, { "SIZE", K_SLIDER, DL_SIZE, 9, 0 }, { "LEG LENGTH", K_SLIDER, DL_LEGS, 9, 0 }, { "BODY LENGTH", K_SLIDER, DL_BODY, 9, 0 },
    { "HEAD SIZE", K_SLIDER, DL_HEAD, 9, 0 }, { "SNOUT", K_SLIDER, DL_SNOUT, 9, 0 }, { "EARS", K_CHOICE, DL_EARS, 8, EARS }, { "EAR SIZE", K_SLIDER, DL_EARSZ, 9, 0 }, { "TAIL", K_CHOICE, DL_TAIL, 7, TAILS },
    { "TAIL LENGTH", K_SLIDER, DL_TAILSZ, 9, 0 }, { "FUR", K_CHOICE, DL_FUR, 4, FURS } };
static const Row R1[] = { { "COAT", K_COLOUR, DL_C1, DOG_NPAL, 0 }, { "2ND COLOUR", K_COLOUR, DL_C2, DOG_NPAL, 0 }, { "PATTERN", K_CHOICE, DL_PAT, DOG_NPAT, PATS }, { "PATTERN COLOUR", K_COLOUR, DL_PATC, DOG_NPAL, 0 }, { "NOSE COLOUR", K_COLOUR, DL_NOSEC, DOG_NPAL, 0 } };
static const Row R2[] = { { "EYE COLOUR", K_CHOICE, DL_EYEC, 8, EYEC }, { "EYE SIZE", K_SLIDER, DL_EYESZ, 9, 0 }, { "EYE STYLE", K_CHOICE, DL_EYEST, 6, EYES }, { "BROW SPOTS", K_CHOICE, DL_BROWS, 2, OFFON },
    { "MOUTH", K_CHOICE, DL_MOUTH, 4, MOUTHS }, { "NOSE SIZE", K_SLIDER, DL_NOSESZ, 9, 0 } };
static const Row R3[] = { { "COLLAR", K_CHOICE, DL_COLLAR, 8, COLLARS }, { "COLLAR COLOUR", K_COLOUR, DL_COLLARC, DOG_NPAL, 0 }, { "HAT", K_CHOICE, DL_HAT, 8, HATS }, { "HAT COLOUR", K_COLOUR, DL_HATC, DOG_NPAL, 0 },
    { "GLASSES", K_CHOICE, DL_GLASS, 4, GLASSES }, { "OUTFIT", K_CHOICE, DL_OUTFIT, 6, OUTFITS }, { "OUTFIT COLOUR", K_COLOUR, DL_OUTC, DOG_NPAL, 0 } };
static const Row R4[] = { { "PLAYFUL", K_PIPS, 0, 11, 0 }, { "LAZY", K_PIPS, 1, 11, 0 }, { "LOYAL", K_PIPS, 2, 11, 0 }, { "HUNGRY", K_PIPS, 3, 11, 0 }, { "BRAVE", K_PIPS, 4, 11, 0 }, { "NAME", K_NAME, 0, 32, 0 }, { "KEEP THIS DOG", K_DONE, 0, 0, 0 } };
static const Row *const TABR[DOG_TABS] = { R0, R1, R2, R3, R4 };
static const u8 TABN[DOG_TABS] = { 11, 5, 6, 7, 7 };
static const char *const TABNM[DOG_TABS] = { "BODY", "COAT", "FACE", "WEAR", "TRAITS + NAME" };
static const s8 TABIC[DOG_TABS] = { IC_HEART, IC_BRUSH, IC_SMILE, IC_SHIRT, IC_STAR };

// The last list entry starts a free custom dog. Each adoption has a fixed
// look and personality, so browsing back to a favourite shows the same dog.
enum { ADOPTION_FEE = 150, N_DOGS = 6 };
static const struct { u8 name, breed, collar, colour, tr[DOG_TR]; } dogs[N_DOGS] = {
    { 12, 1, 2, 10, { 9, 3, 6, 6, 4 } },  // Waffles, corgi
    {  4, 4, 1, 15, { 6, 2, 9, 5, 7 } },  // Luna, husky
    {  9, 3, 3, 14, { 4, 9, 7, 4, 5 } },  // Bear, bulldog
    { 11, 8, 1, 11, { 7, 2, 7, 3, 10 } }, // Scout, shepherd
    { 10, 5, 6, 13, { 6, 4, 8, 9, 3 } },  // Noodle, dachshund
    {  7, 7, 2, 17, { 8, 3, 7, 3, 8 } }   // Pepper, terrier
};
enum { CENTER, REVIEW, EDIT };
static DogLook ed;
static int page, choice, released, tab, row, turn, anim, nameix, msgT;

static void preview(void) {
    if (pet_kind) { ed = pet_dog; return; }
    dog_default(&ed);
    if (choice == N_DOGS) return;
    dog_breed(&ed, dogs[choice].breed);
    ed.look[DL_COLLAR] = dogs[choice].collar;
    ed.look[DL_COLLARC] = dogs[choice].colour;
    memcpy(ed.tr, dogs[choice].tr, DOG_TR);
    strcpy(ed.name, NAMES[dogs[choice].name]);
}
static void find_name(void) {
    nameix = 0;
    for (int i = 0; i < 32; i++) if (!strcmp(NAMES[i], ed.name)) nameix = i;
}
static int keep(void) {
    // There is one saved pet. Editing a dog never resets its food or position.
    if (pet_kind > 1) return 1;
    pet_dog = ed;
    if (!pet_kind) {
        pet_kind = 1; pet_hun = 100; pet_zone = -1; pet_ph = 0;
        sim_note("YOUR NEW DOG FOLLOWS YOU HOME");
    } else sim_note("DOG UPDATED");
    audio_voice(VOICE_YAHOO);
    return 0;
}
void dog_open(int arg) {
    choice = N_DOGS; tab = row = turn = anim = msgT = released = 0;
    page = arg == DOG_CENTER || pet_kind > 1 ? CENTER : EDIT;
    if (page == CENTER) choice = 0;
    if (page == EDIT && arg == DOG_RESUME) {
        ed = dog_edit; tab = dog_tab; row = dog_row;
    } else preview();
    find_name();
}
static int tr_total(void) { int t = 0; for (int i = 0; i < DOG_TR; i++) t += ed.tr[i]; return t; }
static void change(const Row *r, int d) {
    if (r->kind == K_SLIDER || r->kind == K_CHOICE || r->kind == K_COLOUR) {
        int v = (ed.look[r->id] + r->n + d) % r->n;
        if (r->id == DL_BREED) dog_breed(&ed, v); else ed.look[r->id] = (u8)v;
    } else if (r->kind == K_PIPS) {
        int v = ed.tr[r->id] + d; if (v < 0 || v > 10) return;
        if (d > 0 && tr_total() >= 30) { msgT = 90; audio_voice(VOICE_NAH); return; }
        ed.tr[r->id] = (u8)v;
    } else if (r->kind == K_NAME) { nameix = (nameix + 32 + d) % 32; strcpy(ed.name, NAMES[nameix]); }
}
static int center_update(int hd, int pr) {
    if (pr & PAD_CIRCLE) {
        if (page == CENTER) return 0;
        page = CENTER;
        return 1;
    }
    if (page == REVIEW) {
        // Even a repeated press signal cannot carry the first tap into a purchase.
        if (!(hd & PAD_CROSS)) released = 1;
        if (!released || pr != PAD_CROSS || pet_kind) return 1;
        if (sims[player].bore.stage < AG_CHILD || cash < ADOPTION_FEE) {
            audio_voice(VOICE_NAH);
            return 1;
        }
        cash -= ADOPTION_FEE;
        wants_event(&sims[player], W_FUN, 0);
        return keep();
    }
    if (!pet_kind && (pr & (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT))) {
        int d = pr & (PAD_UP | PAD_LEFT) ? -1 : 1;
        choice = (choice + N_DOGS + 1 + d) % (N_DOGS + 1);
        preview();
        return 1;
    }
    if (pr != PAD_CROSS || pet_kind > 1) return 1;
    if (pet_kind == 1 || choice == N_DOGS) {
        page = EDIT;
        tab = row = msgT = 0;
        find_name();
    } else {
        page = REVIEW;
        released = 0;
    }
    return 1;
}
int dog_update(int hd, int pr, int steps) {
    anim += steps;
    if (hd & PAD_L2) turn -= 40 * steps;
    if (hd & PAD_R2) turn += 40 * steps;
    if (page != EDIT) return center_update(hd, pr);
    if (msgT > 0) msgT -= steps;
    if (pr & PAD_CIRCLE) {
        page = CENTER;
        preview();
        return 1;
    }
    // Consume navigation before looking up a row or accepting a selection.
    if (pr & (PAD_L1 | PAD_R1)) {
        int d = !!(pr & PAD_R1) - !!(pr & PAD_L1);
        if (d) { tab = (tab + DOG_TABS + d) % DOG_TABS; row = 0; }
        return 1;
    }
    if (pr & (PAD_UP | PAD_DOWN)) {
        int n = TABN[tab];
        row = (row + n + !!(pr & PAD_DOWN) - !!(pr & PAD_UP)) % n;
        return 1;
    }
    const Row *r = &TABR[tab][row];
    if (pr & (PAD_LEFT | PAD_RIGHT)) change(r, pr & PAD_LEFT ? -1 : 1);
    else if (pr & PAD_SQUARE) { dog_random(&ed, (u32)anim * 7919u + (u32)turn); find_name(); audio_voice(VOICE_FINISHED); }
    else if (pr & PAD_TRIANGLE) { dog_default(&ed); nameix = 0; }
    else if (pr == PAD_CROSS && r->kind == K_NAME) {
        dog_edit = ed; dog_tab = tab; dog_row = row;
        dog_want_name = 1; dog_resume = 1;
        return 0;
    } else if (pr == PAD_START || (pr == PAD_CROSS && r->kind == K_DONE)) return keep();
    return 1;
}

static void line(int y, const char *s, u32 ink) {
    ui_fit_box(168, y, 138, 14, TX_CENTER | TX_MID, s, ink);
}
static void center_draw(void) {
    char b[36];
    ui_window(162, 8, 150, 224, page == REVIEW ? "ADOPT A DOG" : "PET CENTER", IC_HEART);
    if (pet_kind) {
        line(38, "ONE PET PER FAMILY", UI_SOFT);
        sprintf(b, "FOOD %d%%", pet_hun);
        line(65, b, pet_hun <= 20 ? UI_BADT : UI_GOODT);
        ui_bar(180, 82, 114, 10, pet_hun, pet_hun <= 20 ? UI_RED : UI_GREEN);
        ui_icon_disc(237, 115, 20, IC_FOOD, UI_BLUE2, UI_WHITE);
        line(130, "FRIDGE  FEED $3", UI_INK);
        line(148, "TV  PLAY WITH PET", UI_INK);
        if (pet_kind == 1) ui_button(170, 190, 134, 22, "EDIT DOG  FREE", IC_BRUSH, 1);
        else line(192, "YOUR CAT LIVES HERE", UI_BLUE2);
    } else if (page == REVIEW) {
        for (int i = 0; i < DOG_TR; i++) {
            int y = 36 + i * 18;
            ui_text(172, y, 1, TRN[i], UI_INK);
            ui_bar(242, y, 58, 8, ed.tr[i] * 10, UI_BLUE);
        }
        sprintf(b, "ADOPT %s?", ed.name); line(132, b, UI_BLUE2);
        sprintf(b, "ADOPTION FEE $%d", ADOPTION_FEE); line(149, b, UI_INK);
        sprintf(b, "CASH $%ld", cash); line(166, b, UI_SOFT);
        if (sims[player].bore.stage < AG_CHILD) line(193, "SWITCH BORES FIRST", UI_BADT);
        else if (cash < ADOPTION_FEE) line(193, "NOT ENOUGH CASH", UI_BADT);
        else { sprintf(b, "$%ld LEFT", cash - ADOPTION_FEE); line(193, b, UI_GOODT); }
    } else {
        sprintf(b, "ADOPT A DOG  $%d", ADOPTION_FEE); line(32, b, UI_BLUE2);
        for (int i = 0; i < N_DOGS; i++) {
            int y = 50 + 18 * i;
            ui_item(166, y, 142, 17, choice == i);
            ui_fit_box(172, y, 54, 17, TX_MID, NAMES[dogs[i].name], choice == i ? UI_BLUE2 : UI_INK);
            ui_fit_box(228, y, 74, 17, TX_RIGHT | TX_MID, dog_breed_name[dogs[i].breed], UI_SOFT);
        }
        ui_item(166, 164, 142, 20, choice == N_DOGS);
        line(167, "CREATE A DOG  FREE", UI_GOODT);
        sprintf(b, "CASH $%ld", cash);
        line(188, b, UI_INK);
        line(205, "ONE PET PER FAMILY", UI_SOFT);
    }
}
static void editor_draw(void) {
    int top = ui_window(162, 8, 150, 224, TABNM[tab], TABIC[tab]);
    const Row *rows = TABR[tab];
    int n = TABN[tab], first = MAX(0, row - 7), shown = MIN(n, first + 8);
    for (int i = first; i < shown; i++) {
        const Row *r = &rows[i];
        int y = top + (i - first) * 24, sel = i == row;
        if (sel) ui_item(166, y, 142, 24, 1);
        if (r->kind == K_DONE) { line(y + 4, r->label, UI_GOODT); continue; }
        ui_text(172, y + 1, 1, r->label, sel ? UI_BLUE2 : UI_INK);
        if (sel) ui_textr(300, y + 1, 1, "<  >", UI_BLUE2);
        if (r->kind == K_SLIDER) ui_slider(172, y + 13, 128, ed.look[r->id], 9, sel);
        else if (r->kind == K_PIPS) ui_pips(172, y + 13, ed.tr[r->id], 10, UI_AMBER);
        else if (r->kind == K_COLOUR) {
            int cr, cg, cb, col = ed.look[r->id] % DOG_NPAL;
            dog_pal(col, &cr, &cg, &cb);
            ui_round(172, y + 12, 24, 9, 3, UI_RGB(cr, cg, cb), UI_RGB(cr * 3 / 4, cg * 3 / 4, cb * 3 / 4), 0);
            ui_text(202, y + 12, 1, dog_pal_name[col], UI_SOFT);
        } else {
            const char *v = r->kind == K_NAME ? ed.name : r->names[ed.look[r->id] % r->n];
            ui_fit_box(170, y + 11, 134, 12, TX_RIGHT | TX_MID, v, UI_SOFT);
        }
    }
    if (n > 8) ui_scrollbar(306, top, 192, first, shown - first, n);
    if (tab == 4) {
        char b[32]; sprintf(b, "TRAIT POINTS %d / 30", tr_total());
        line(209, msgT > 0 ? "30 POINT LIMIT" : b, msgT > 0 ? UI_BADT : UI_SOFT);
    }
}
void dog_draw(void) {
    gfx_set_clear(14, 16, 24); gfx_set_ambient(100, 100); gfx_sky(0x6a5040u, 0xb09070u);
    // The model faces +Z. Start three-quarters towards the viewer, centered
    // in the left pane, and pull back slightly for large dogs.
    int cat = pet_kind > 1, bz = -(6 * TILE), pitch = 190, dist = 380;
    if (!cat) {
        // Long custom snouts and whip tails can swing past the TV's safe area.
        int nose = 68 + (ed.look[DL_BODY] + ed.look[DL_HEAD] + ed.look[DL_SNOUT]) * 4;
        int tail = 56 + ed.look[DL_BODY] * 4 + ed.look[DL_TAILSZ] * 7;
        dist = 440 + ed.look[DL_SIZE] * 24 + MAX(0, MAX(nose, tail) - 130) * 4;
    }
    int fx = -dist * 5 / 16, fy = -dist / 14, yaw = (4096 - 630 + turn / 4) & 4095;
    setVector(&cam.at, fx, fy, bz);
    setVector(&cam.eye, fx, fy - ((dist * isin(pitch)) >> 12), bz + ((dist * icos(pitch)) >> 12));
    gfx_camera_update(); gfx_set_fog(0, 0);
    VECTOR p; setVector(&p, 0, 0, bz); gfx_shadow(&p, 140);
    if (cat) items_draw_pet(0, bz, yaw, 0, 2, pet_col, anim * 20);
    else items_draw_dog(0, bz, yaw, 0, &ed, anim * 20);
    ui_card(8, 8, 148, 34);
    ui_fit_box(12, 11, 140, 14, TX_CENTER | TX_MID, cat ? "YOUR CAT" : ed.name, UI_BLUE2);
    ui_fit_box(12, 24, 140, 14, TX_CENTER | TX_MID, cat ? "FAMILY PET" : dog_breed_name[ed.look[DL_BREED] % DOG_NBREED], UI_SOFT);
    ui_card(8, 168, 148, 64);
    if (page == EDIT) {
        editor_draw();
        ui_hints(82, 172, TABR[tab][row].kind == K_NAME ? "L1 R1 TAB|X TYPE" : "L1 R1 TAB", 1);
        ui_hints(82, 200, "SQ RANDOM|TRI RESET", 1);
        ui_hints(82, 214, "START KEEP|O BACK", 1);
    } else {
        center_draw();
        if (page == REVIEW) {
            if (sims[player].bore.stage >= AG_CHILD && cash >= ADOPTION_FEE)
                ui_hints(82, 200, "X ADOPT FOR $150", 1);
        } else if (!pet_kind) {
            ui_hints(82, 172, "DPAD BROWSE", 1);
            ui_hints(82, 200, choice == N_DOGS ? "X CREATE" : "X MEET DOG", 1);
        } else if (!cat) ui_hints(82, 200, "X EDIT DOG", 1);
        ui_hints(82, 214, page == REVIEW ? "O BACK" : "O LEAVE", 1);
    }
    ui_hints(82, 186, "L2 R2 TURN", 1);
}
__attribute__((section(".ovl_head"), used)) const OvlHead ovl_head = { OVL_MAGIC, dog_open, dog_update, dog_draw };

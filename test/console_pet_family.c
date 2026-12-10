// The pet option belongs to the final Create a Bore confirmation. Exercise
// that modal and its real drawing code independently of the rest of the studio.
#include <assert.h>
#define ovl_head create_ovl_head
#include "../src/create_ui.c"

extern void pet_screen(void (*draw)(void), int family);
static int commits, installed;
int ovl_installed(const char *file) { assert(!strcmp(file, "DOG.OVL")); return installed; }
static void commit_bore(int edit) { commits++; }
static void open_traits(int edit) {}
const CasPick tr_cas = { .commit = commit_bore, .open = open_traits };
const CasPick *cas_pick;
int cas_step;
void tr_names_fill(void) {}
void tr_page_open(void) {}

void test_family(int toggle, int yes, int back) {
    cr_open(0); modal = 1;
    assert(!pet_available && modal_update(toggle) == 1 && !family_pet);
    installed = 1;
    cr_open(0); modal = 1;
    pet_screen(draw_modal, 1);
    assert(modal_update(toggle | yes) == 1 && family_pet && !sim_want_dog);
    pet_screen(draw_modal, 1);
    assert(modal_update(back | yes) == 1 && !commits && !sim_want_dog);
    cr_open(0); modal = 1;
    assert(!family_pet && modal_update(yes) == 2 && commits == 1 && !sim_want_dog);
    cr_open(1); modal = 1;
    assert(modal_update(toggle) == 1 && !family_pet);
    assert(modal_update(yes) == 2 && commits == 2 && !sim_want_dog);
    cr_open(0); modal = 1;
    assert(modal_update(toggle) == 1 && family_pet && !sim_want_dog);
    assert(modal_update(yes) == 2 && commits == 3 && sim_want_dog == DOG_CENTER);
}

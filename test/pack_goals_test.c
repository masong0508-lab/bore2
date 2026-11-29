/* Exercise the real overlay's reward and claim visibility, without a GPU. */
#include "../ports/dreamcast/psx/psxpad.h"
#include "../src/pack_ui.c"
#include <assert.h>

Sim sims[MAX_SIMS];
int player, realm_mis, arcade_tix, fight_wins, fight_champ, dj_xp;
int space_done, pet_kind, pet_hun, fm_earned;
u32 gach;
long cash;
u8 pk_ext[PKX_LIVE], pk_data[48], space_tech[3];
u16 fm_buyers;
Band band;
DogLook pet_dog;
int band_count(void) { return 0; }
int space_cert(void) { return 0; }
void audio_voice(int voice) { (void)voice; }
void sim_note(const char *message) { (void)message; }

int main(void) {
    pet_kind = 1;
    pet_hun = 90;
    strcpy(pet_dog.name, "Rex");
    /* Three old goals still pay $700; mastery now requires the two new ones. */
    assert(claim(7) == 3);
    assert(cash == 700 && pk_ext[7] == 0x07);
    assert(!gdone(7, 3) && !gdone(7, 4));
    /* Byte 18 is in the pre-existing 24-byte live save extension. */
    pk_ext[18] = 5;
    pet_dog.look[DL_COLLAR] = 1;
    assert(gdone(7, 3) && gdone(7, 4));
    assert(claim(7) == 3);
    assert(cash == 5000 && pk_ext[7] == 0x9f);
    assert(claim(7) == 0 && cash == 5000);

    /* A legacy three-goal master keeps its reward bit and never gets paid twice. */
    pk_ext[7] = 0x87;
    cash = 1000;
    assert(claim(7) == 2);
    assert(cash == 2300 && pk_ext[7] == 0x9f);
    assert(claim(7) == 0 && cash == 2300);

    /* All goal claims with a missing bonus must visibly offer a claim. */
    pk_ext[7] = 0x1f;
    assert(nready(7) == 1);
    assert(claim(7) == 1 && cash == 5300 && pk_ext[7] == 0x9f);
    assert(nready(7) == 0 && claim(7) == 0 && cash == 5300);
    puts("Real pack goals and legacy reward migration: PASS");
    return 0;
}

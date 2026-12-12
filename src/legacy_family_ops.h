/* Synchronous cold-family operations. The PS1 creator overlay executes
 * these requests only while loaded; the engine retains page buffers,
 * archives, controller state and live residents. No pointer is retained. */
#ifndef BORE2_LEGACY_FAMILY_OPS_H
#define BORE2_LEGACY_FAMILY_OPS_H
#include "legacy_family_apply.h"
enum { LF_READ=1, LF_MATCH, LF_APPLY };
typedef struct {
    int op, count, apply;
    const LtPages *pages;
    LhHouse *house;
    const LtArchive *archive;
    const LtRecord **cards;
    const LtRecord *card;
    const Sim *resident;
    const uint8_t *slots;
    Sim *residents;
} LegacyFamilyRequest;
#ifdef BORE_LEGACY_DRAW_OVERLAY
extern const LegacyFamilyRequest *legacy_family_current;
#endif
#if !defined(BORE_LEGACY_DRAW_OVERLAY) || defined(BORE_LEGACY_FAMILY_IMPLEMENTATION)
static int legacy_family_execute(const LegacyFamilyRequest*r){
    if(!r)return LHP_INVALID;
    switch(r->op){
    case LF_READ:
        if(!r->pages||!r->house||!r->archive||!r->cards||!lh_complete(r->pages,r->house))return LHP_INVALID;
        return legacy_family_records(r->house,r->archive,r->cards);
    case LF_MATCH:
        return r->card&&r->resident&&legacy_family_identity(r->card,r->resident);
    case LF_APPLY:
        if(!r->house||!r->cards)return LHP_INVALID;
        return legacy_family_apply_refs(r->house,r->cards,r->house->count,r->slots,r->residents,r->count,r->apply);
    default:return LHP_INVALID;
    }
}
#endif
#endif

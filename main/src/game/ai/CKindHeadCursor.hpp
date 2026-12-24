/* game/ai/CKindHeadCursor.hpp - CKindHeadCursor (the name is a guess, named after its job): a CBitCursor over the players (index is the
   player, at +0x0C of the base), with the kind being scanned. The fields after the base: the value at +0x14 (the kind the cursor is on),
   the found object at +0x18 (0 when none), the kind to restart from at +0x1C and the last kind at +0x20. Next walks the chain of the
   found object (the next id is the word at +0x2A) and skips objects whose dword at +0x14 has 0x4000000 (OutOfAction) set; when the
   chain is done the value rises (the first object of each kind from the lookup), and past kindLimit the player cursor advances
   (CBitCursor::Advance) and the value restarts at kind. The two Next functions differ only in the first-object lookup:
   CSettlers::Lookup (0x455720) or the word table at 0x732058 (index kind + 6 * player). Same layout as CBuildingKindCursor, whose
   Next (0x50C370) uses CBuildingLists::FirstObject. Namespace game::ai. */
#ifndef S4R_CKINDHEADCURSOR_HPP
#define S4R_CKINDHEADCURSOR_HPP

#include "msvc6.h"
#include "game/ai/CBitCursor.hpp"

namespace game::ai {

class CKindHeadCursor : public CBitCursor {
public:
    uint32_t value;      /* +0x14: the kind the cursor is on */
    uint32_t found;      /* +0x18: the object the cursor stands on (0 when none) */
    uint32_t kind;       /* +0x1C: the kind the value restarts from */
    uint32_t kindLimit;  /* +0x20: the last kind; past it the player cursor advances */

    /* 0x50BDD0 (thiscall; ret 0): NextSettler. The next object of the chain that lacks 0x4000000, the first of a kind from
       CSettlers::Lookup(player, value) when the chain is done. Returns the object id, or 0 at the end (found is then 0). */
    uint32_t NextSettler();

    /* 0x50C0A0 (thiscall; ret 0): NextWordHead. The same walk, with the first object of a kind from the word table at 0x732058. */
    uint32_t NextWordHead();

private:
    /* the shared walk; headOf(player, kind) gives the first object of a kind (0 when none) */
    template <typename HeadOf>
    uint32_t NextWith(HeadOf headOf);
};

}

static_assert(sizeof(game::ai::CKindHeadCursor) == 0x24, "CKindHeadCursor is the CBitCursor (0x14) and four dwords");

uint32_t CC_THISCALL S4R_CKindHeadCursor_NextSettler(game::ai::CKindHeadCursor *self); /* 0x50BDD0 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CKindHeadCursor_NextWordHead(game::ai::CKindHeadCursor *self); /* 0x50C0A0 (thiscall, ret 0) */

#endif

/* game/roles/CWarriorBehavior.hpp - CWarriorBehavior (RTTI vtable 0x5CC704): the warrior behaviour, a mixin sub-object.
   The soldier's role (CSoldierRole) embeds it at its +0x30; the catapult and the warship embed their own mixins (see
   docs/open-points.md, section 3.5). The mixin is 0x18 bytes (the soldier's +0x48 follows it). Its virtual slot 0 is
   Init (0x47B350); slots 1 to 4 are pure (0x5B037A) in this vtable, and the soldier's live vtable 0x5C9664 replaces
   them with its own overrides. The field +4 points into a table of 100-byte records at 0x778A68 (one per warrior
   state), not to a vtable. The field names come from the code of Init; the owners of the fields are not known. */
#ifndef S4R_CWARRIORBEHAVIOR_HPP
#define S4R_CWARRIORBEHAVIOR_HPP

#include "msvc6.h"

namespace game::simulation {
class ObjectBase;
}

namespace game {
namespace roles {

class CWarriorBehavior {
public:
    /* 0x47B320 (thiscall, no arguments; ret 0; returns this): the constructor. Stores the vtable 0x5CC704 at +0 and the
       record table start 0x778A68 at +4, and zeroes the fields +8 to +0x14. */
    CWarriorBehavior *Construct();

    /* 0x47B350 (thiscall, three arguments: the object, the target id (or the second argument), the flags; ret 0xC):
       the virtual slot 0. Sets the record, the target and the flags from the object and the arguments, then sends
       the state to the object's notify slot (see CWarriorBehavior.cpp). */
    void Init(game::simulation::ObjectBase *obj, int target, unsigned flags);

    /* 0x47D3B0 (thiscall on the mixin, two stack arguments: the settler and the entry object; ret 8; returns al): the target test
       of the warrior (and of the catapult and the warship mixins, which share its layout: not verified here). The record's dword
       at +0x14 and the search mask of the settler's player decide it; see CWarriorBehavior.cpp. */
    bool Accepts(game::simulation::ObjectBase *settler, game::simulation::ObjectBase *entry);

    /* 0x47B780 (thiscall on the mixin, three stack arguments: the settler, the tick, the flags; ret 0xC; returns eax, which the
       callers 0x459ebc and 0x45be13 hand on): the behaviour's step, by `mode`. The flag 0x10 stops the search for a new target.
       The name is a guess. */
    uint32_t Step(game::simulation::ObjectBase *settler, uint32_t tick, uint32_t stepFlags);

    /* the table that `record` points into: the handlers of a warrior state, called with the mixin as this */
    struct Record {
        uint8_t(CC_THISCALL *canSearch)(CWarriorBehavior *, game::simulation::ObjectBase *);               /* +0x00 */
        uint8_t(CC_THISCALL *keepsTarget)(CWarriorBehavior *, game::simulation::ObjectBase *, uint32_t);   /* +0x04 */
        int32_t(CC_THISCALL *findNear)(CWarriorBehavior *, game::simulation::ObjectBase *);                /* +0x08 */
        int32_t(CC_THISCALL *findFar)(CWarriorBehavior *, game::simulation::ObjectBase *, uint32_t *);     /* +0x0C */
        uint32_t engageArg;  /* +0x10: the third argument of the mixin's virtual slot 3 */
        uint32_t unused14;   /* +0x14: read by Accepts */
        int32_t  range18;    /* +0x18: added with 1 to the own range for the follow test of mode 7 */
        int32_t  level1C;    /* +0x1C: above 1 the far search has the second try 0x47CE60 */
        uint8_t  pad20[100 - 0x20];
    };

    void *vtable;         /* +0x00: the vtable 0x5CC704 (stored by Construct; the soldier's live one is 0x5C9664) */
    uint8_t *record;      /* +0x04: the record of the warrior state (100 bytes each, table 0x778A68) */
    uint8_t mode;         /* +0x08: the mode (0 default, 1, 4, 5 special, 6, 7) */
    uint8_t pad09;        /* +0x09: zero after Init; Step sets bit 1 for a target from the far search */
    uint16_t word0A;      /* +0x0A: the low word of the target in the special mode, else zero */
    int target;           /* +0x0C: the second argument (or -1 without the flag bits 0x700000) */
    uint32_t flags;       /* +0x10: the flags of the argument, with the owner's high nibble (byte +0x20 >> 4) */
    uint32_t field14;     /* +0x14: zero after Init */
};

static_assert(sizeof(CWarriorBehavior) == 0x18, "the mixin is 0x18 bytes");
static_assert(offsetof(CWarriorBehavior, vtable) == 0x00, "vtable");
static_assert(offsetof(CWarriorBehavior, record) == 0x04, "record");
static_assert(offsetof(CWarriorBehavior, mode) == 0x08, "mode");
static_assert(offsetof(CWarriorBehavior, word0A) == 0x0A, "word0A");
static_assert(offsetof(CWarriorBehavior, target) == 0x0C, "target");
static_assert(offsetof(CWarriorBehavior, flags) == 0x10, "flags");
static_assert(offsetof(CWarriorBehavior, field14) == 0x14, "field14");

}
}

/* the hook entries (thiscall) */
game::roles::CWarriorBehavior *CC_THISCALL S4R_CWarriorBehavior_Construct(game::roles::CWarriorBehavior *self);
void CC_THISCALL S4R_CWarriorBehavior_Init(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *obj,
                                           int target, unsigned flags);
bool CC_THISCALL S4R_CWarriorBehavior_Accepts(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler,
                                              game::simulation::ObjectBase *entry); /* 0x47D3B0 (ret 8) */

#endif

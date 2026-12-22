/**
 * @file CWarriorBehavior.cpp
 * @brief CWarriorBehavior (RTTI, vtable 0x5CC704), the warrior-behaviour mixin embedded in the soldier at +0x30
 * @details
 *   `src/game/roles/CWarriorBehavior.cpp` (with `CWarriorBehavior.hpp`)
 *   Construct (0x47B320: the mixin's vtable 0x5CC704, the record table 0x778A68 at +4, the fields +8 to +0x14 cleared;
 *   hooked). Init (0x47B350: the virtual slot 0, three arguments, ret 0xC; hooked). Original: the mixin's slots 1 to 4
 *   (the soldier's overrides 0x45CD60, 0x45CFB0, 0x45CD90, 0x45CF80 and the catapult and warship ones; see
 *   `docs/open-points.md, section 3.5`).
 */

/* CWarriorBehavior.cpp - CWarriorBehavior (CWarriorBehavior.hpp): 0x47B320 (the constructor), 0x47B350 (Init). */
#include "s4.h"
#include "game/roles/CWarriorBehavior.hpp"
#include "game/objects/ObjectBase.hpp"
#include "util/SoldierWatch.hpp"

using game::simulation::SettlerKind;

/* the record table: 100-byte records, one per warrior state (Init indexes it with state * 100) */
#define WARRIOR_RECORD_TABLE    0x00778A68
#define WARRIOR_RECORD_SIZE     100
/* the vtable of the mixin itself (RTTI CWarriorBehavior) */
#define WARRIOR_BEHAVIOR_VTABLE 0x005CC704
/* the offset of the notify object (its class is not known) in the object: its vtable slot 2 receives the state */
#define OBJECT_NOTIFY_OFFSET    0x54
#define NOTIFY_SLOT             2

namespace game {
namespace roles {

namespace {

/* the kind (word +0x0C) minus 0x23 indexes this table (0 to 0x1C); the value is a case of kCaseState (6 = no case) */
const uint8_t kKindCase[0x1D] = {
    0, 0, 0, 1, 1, 1, 2, 2, 2, 6, 6, 3, 6, 6, 6, 6, 6, 6, 6, 4, 6, 6, 6, 6, 6, 6, 5, 5, 5,
};
/* the state of each case 0 to 5 (case 6 keeps the state of the object) */
const uint32_t kCaseState[6] = { 0xF, 0x10, 0x11, 0x13, 0x12, 0x14 };

}

/* 0x47B320 (thiscall, no arguments; ret 0; returns this) */
CWarriorBehavior *CWarriorBehavior::Construct()
{
    mode = 0;
    pad09 = 0;
    word0A = 0;
    target = 0;
    flags = 0;
    field14 = 0;
    record = reinterpret_cast<uint8_t *>(WARRIOR_RECORD_TABLE);
    vtable = reinterpret_cast<void *>(WARRIOR_BEHAVIOR_VTABLE);
    return this;
}

/* 0x47B350 (thiscall, three arguments: the object, the target, the flags; ret 0xC). Steps, as the original:
   1. The state: the object's state nibble (field +0x14 & 0xF). When that is 4 or the kind (word +0x0C) is 0x2E, and the kind
      is in 0x23..0x3F, the kind maps to a case through kKindCase; cases 0 to 5 give kCaseState, case 6 keeps the nibble.
   2. The record: +4 = the table 0x778A68 + state * 100.
   3. The target (+0x0C): the second argument when the flags have bits 0x700000, else -1.
   4. The flags (+0x10): the owner's high nibble (byte +0x20 >> 4) or the flags with their low nibble cleared.
   5. The mode (+0x08) from the bits 0x700000 of the flags: 0x100000 -> 1, 0x200000 and 0x300000 -> 4, 0x500000 -> 6,
      0x600000 -> 7, 0x700000 -> 5 (the special case below), otherwise 0.
   6. Special mode 5: the low word of the target goes to +0x0A, +0x0C and +0x14 are zeroed, +9 is zeroed, and the function
      returns without a notify.
   7. Otherwise: +0x09 = 0, +0x0A = 0, +0x14 = 0; then the object's notify object (at +0x54) receives the state through its
      vtable slot 2 (thiscall, the target and the value (flags & 0x1060) | 0x2000, callee ret 8). */
void CWarriorBehavior::Init(game::simulation::ObjectBase *obj, int target, unsigned flags)
{
    util::SoldierWatchRegister(obj); /* TEST ONLY: debug watch, active only with S4REBUILD_WATCH=1 */
    unsigned state = obj->FlagClass();
    unsigned kind = obj->type;
    if (state == 4 || kind == static_cast<unsigned>(SettlerKind::Saboteur)) {
        unsigned k = kind - static_cast<unsigned>(SettlerKind::Medic_01);
        if (k < sizeof(kKindCase) / sizeof(kKindCase[0])) {
            unsigned caseNo = kKindCase[k];
            if (caseNo < 6)
                state = kCaseState[caseNo];
        }
    }

    record = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(WARRIOR_RECORD_TABLE)) + state * WARRIOR_RECORD_SIZE;
    this->target = (flags & 0x700000) ? target : -1;

    uint32_t combined = (static_cast<uint32_t>(obj->byte20) >> 4) | (flags & 0xFFFFFFF0u);
    this->flags = combined;

    uint32_t bits = combined & 0x700000;
    uint8_t mode = 0;
    if (bits > 0x500000) {
        if (bits == 0x600000) {
            mode = 7;
        } else if (bits == 0x700000) {
            /* the special mode: the target's low word, no notify */
            this->mode = 5;
            pad09 = 0;
            word0A = static_cast<uint16_t>(target);
            this->target = 0;
            field14 = 0;
            return;
        }
    } else if (bits == 0x500000) {
        mode = 6;
    } else if (bits == 0x100000) {
        mode = 1;
    } else if (bits == 0x200000 || bits == 0x300000) {
        mode = 4;
    }

    this->mode = mode;
    pad09 = 0;
    word0A = 0;
    field14 = 0;

    void *notify = *reinterpret_cast<void **>(reinterpret_cast<char *>(obj) + OBJECT_NOTIFY_OFFSET);
    uint32_t value = (combined & 0x1060u) | 0x2000u;
    ((void (CC_THISCALL *)(void *, int, uint32_t))VFUNC(notify, NOTIFY_SLOT))(notify, this->target, value);
}

}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL game::roles::CWarriorBehavior *S4R_CWarriorBehavior_Construct(game::roles::CWarriorBehavior *self)
{
    return self->Construct();
}

/* hook entry: 0x47B350 (thiscall, three arguments; ret 0xC) */
CC_THISCALL void S4R_CWarriorBehavior_Init(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *obj,
                                           int target, unsigned flags)
{
    self->Init(obj, target, flags);
    S4R_NO_TAIL_JUMP();
}

/**
 * @file CEventHelper.cpp
 * @brief CEventHelper (guess: no RTTI class; a settler role family helper, called by CThiefRole::TakenByHelper and by 0x44C0D8, 0x44D288, 0x451705, 0x45254A, 0x45C768 (originals))
 * @details
 *   `src/game/roles/CEventHelper.cpp` (with `CEventHelper.hpp`)
 *   Take (0x452E80, thiscall: the role in ecx, the settler and the event; ret 8, hooked): flags <= 0 gives false; otherwise the ferry search (CFerrySearch::Find with x = flags >> 16, y = flags & 0xFFFF); a ferry of the same owner (byte +0x20 >> 4) that 0x466840 (original) does not refuse takes the event (true). Otherwise the role's target (word +0x20) is cast to the ferry type (0x5B03B0, original import) and its virtual slots 31 (0x7C) and 16 (0x40) get the settler's id; the result is false. Boundary (original): 0x466840 and the RTTI import 0x5B03B0; the virtual slots are called on an object of unknown type. Checked: checkrets 2146 hooks, 0 mismatches; dark-test seed with the hook skipped and on (see the table above).
 */

/* CEventHelper.cpp - CEventHelper (CEventHelper.hpp, a guess): 0x452E80 (Take) */
#include "s4.h"
#include "game/roles/CEventHelper.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CFerrySearch.hpp"

namespace game {
namespace roles {

namespace {

/* the original's __RTDynamicCast import and the ferry ship type descriptors (the same cast as CFerrySearch::Find) */
#define HELPER_RTDYNAMICCAST ((void *(CC_CDECL *)(void *, int, const void *, const void *, int))0x005B03B0)
#define HELPER_SRC_TYPE      ((const void *)0x00626AD8)
#define HELPER_DST_TYPE      ((const void *)0x0062A028)
/* 0x466840 (thiscall on the ferry, one argument: the settler's id; ret 4): the check that takes the event */
#define HELPER_CHECK_466840  ((int (CC_THISCALL *)(void *, int))0x00466840)
/* the object table: ObjectBase pointers indexed by id */
#define HELPER_OBJECTS       ((game::simulation::ObjectBase *const *)0x00738A4C)

}

/* 0x452E80 (thiscall; ret 8) */
bool CEventHelper::Take(ISettlerRole *self, game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    const int32_t flags = static_cast<int32_t>(ev->flags);
    if (flags <= 0) {
        return false;
    }
    const int x = flags >> 16;
    const int y = flags & 0xFFFF;
    void *ferry = game::CFerrySearch::Find(x, y);
    if (ferry != nullptr) {
        game::simulation::ObjectBase *ferryObj = static_cast<game::simulation::ObjectBase *>(ferry);
        /* the same owner (the high nibble of byte +0x20) */
        if (((ferryObj->byte20 ^ settler->byte20) & 0xF0) == 0 && HELPER_CHECK_466840(ferry, settler->id) == 0) {
            return true;
        }
    }
    /* the role's target object, cast to the ferry ship type: its slots 31 and 16 get the settler's id */
    if (self->word20 == 0) {
        return false;
    }
    void *target = HELPER_RTDYNAMICCAST(HELPER_OBJECTS[self->word20], 0, HELPER_SRC_TYPE, HELPER_DST_TYPE, 0);
    if (target != nullptr) {
        ((void(CC_THISCALL *)(void *, int))VFUNC(target, 31))(target, settler->id);
        ((void(CC_THISCALL *)(void *, int))VFUNC(target, 16))(target, settler->id);
    }
    return false;
}

}
}

bool CC_THISCALL S4R_CEventHelper_Take(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    const bool taken = game::roles::CEventHelper::Take(self, settler, ev);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
    return taken;
}

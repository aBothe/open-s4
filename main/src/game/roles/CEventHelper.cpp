/* CEventHelper.cpp - CEventHelper (CEventHelper.hpp, a guess): 0x452E80 (Take) */
#include "s4.h"
#include "game/roles/CEventHelper.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/ObjectBase.hpp"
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

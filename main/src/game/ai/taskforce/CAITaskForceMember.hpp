/* game/ai/taskforce/CAITaskForceMember.hpp - CAITaskForceMember: the AI's record of one object, and the node of a task
   force's child list. 0x18 bytes, no vtable and no RTTI (the name is a guess from its use). It is allocated and attached to
   the object (ObjectBase::aiMember) by 0x508400 (game::ai::AttachRecord), constructed by 0x507EB0 (the id, the rest zero) and
   released by 0x507EE0 (Release). Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEMEMBER_HPP
#define S4R_CAITASKFORCEMEMBER_HPP

#include "msvc6.h"

namespace game::ai::entities {
class CAIEntityInfoEx;
}

namespace game::ai::taskforce {

class CAITaskForce;

class CAITaskForceMember {
public:
    uint16_t id;               /* +0x00: the id of the object the record belongs to */
    uint16_t pairedId;         /* +0x02: the id of another object this one is paired with, 0 when none (name from the
                                  intruder combat agent, which stores the intruding unit here, and the tower agent) */
    uint32_t stamp;            /* +0x04: cleared by AddChild (0x5147B0); the geologist and pioneer agents store the tick of
                                  their last order here */
    CAITaskForce *owner;       /* +0x08: the task force the object is a member of, 0 when none */
    CAITaskForceMember *prev;  /* +0x0C: the previous member of the owner's child list */
    CAITaskForceMember *next;  /* +0x10: the next member of the owner's child list */
    entities::CAIEntityInfoEx *info; /* +0x14: the object's AI entity info (created by 0x507F10, e.g. a CAIEntityInfoTower); its
                                  slot 0 is the scalar deleting destructor */

    /* 0x507EE0 (thiscall, no arguments; ret 0), the destructor body: the record leaves its task force (the owner's slot 6,
       RemoveChild) and its entity info is deleted; both pointers are cleared. The memory is freed by the caller. */
    void Release();

    /* 0x507EB0 (thiscall, one stack argument: the id, read as its low word; ret 4; returns this): the constructor body. The id is
       stored, every other field is zero. The memory is given by the caller. */
    CAITaskForceMember *Construct(uint16_t id);

    /* 0x507F10 (thiscall, one stack argument: the kind; ret 4; returns the info): the holder's setter. When the info is set and its
       kind (the byte at +4) equals the argument, the info is returned. Otherwise an info that is set is freed (slot 0 with flag 1)
       and cleared, then CAIEntityInfoTower::Create(kind) makes the new info (null for any kind but 0), which is stored and returned. */
    entities::CAIEntityInfoEx *SetInfo(uint32_t kind);
};

static_assert(offsetof(CAITaskForceMember, id) == 0x00, "CAITaskForceMember layout");
static_assert(offsetof(CAITaskForceMember, pairedId) == 0x02, "CAITaskForceMember layout");
static_assert(offsetof(CAITaskForceMember, stamp) == 0x04, "CAITaskForceMember layout");
static_assert(offsetof(CAITaskForceMember, owner) == 0x08, "CAITaskForceMember layout");
static_assert(offsetof(CAITaskForceMember, prev) == 0x0C, "CAITaskForceMember layout");
static_assert(offsetof(CAITaskForceMember, next) == 0x10, "CAITaskForceMember layout");
static_assert(offsetof(CAITaskForceMember, info) == 0x14, "CAITaskForceMember layout");
static_assert(sizeof(CAITaskForceMember) == 0x18, "CAITaskForceMember size");

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForceMember.cpp) */
void CC_THISCALL S4R_CAITaskForceMember_Release(game::ai::taskforce::CAITaskForceMember *self); /* 0x507EE0 (ret 0) */
game::ai::entities::CAIEntityInfoEx *CC_THISCALL S4R_CAITaskForceMember_SetInfo(game::ai::taskforce::CAITaskForceMember *self, uint32_t kind); /* 0x507F10 (ret 4) */
game::ai::taskforce::CAITaskForceMember *CC_THISCALL S4R_CAITaskForceMember_Construct(game::ai::taskforce::CAITaskForceMember *self, uint32_t id); /* 0x507EB0 (ret 4) */

#endif

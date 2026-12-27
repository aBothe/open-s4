/* game/simulation/FlyingEntityBuckets_RemoveCountedAndKill.cpp - FlyingEntityBuckets::RemoveCountedAndKill (0x46F350), a member of
   FlyingEntityBuckets (see FlyingEntityBuckets.hpp). The name is a guess: it unlinks the object from its bucket (Remove, 0x46F440, rebuilt),
   counts the bucket down, calls the object's virtual slot 4 (+0x10) and kills the id in the object manager (CMapObjectMgr::Kill, 0x476070). */
#include "s4.h"
#include "game/simulation/FlyingEntityBuckets.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/objects/ObjectBase.hpp"

/* 0x46F350 (thiscall, one stack argument: the id; ret 4). The owner is the high nibble of the byte at +0x20 and the sub-kind the word
   at +0xC of the object; both are read before Remove runs (as in the original). The bucket is sub + 2 * owner. The result is the eax of
   CMapObjectMgr::Kill (0x476070, thiscall, ret 8), which the original leaves in eax. */
uint32_t game::simulation::FlyingEntityBuckets::RemoveCountedAndKill(uint32_t id)
{
    const ObjectBase *object = CObjectList::Instance()[id];
    const int owner = static_cast<int>(object->playerAndRace >> 4);
    const int sub = static_cast<int>(object->type);
    Remove(owner, sub, id);
    counts[sub + 2 * owner] -= 1;

    ObjectBase *const killedObject = CObjectList::Instance()[id];
    reinterpret_cast<void(CC_THISCALL *)(void *)>(VFUNC(killedObject, 4))(killedObject);
    return CMapObjectMgr::Current()->Kill(id, 0);
}

/* hook entry of 0x46F350: thiscall, the list in ecx, one stack argument (ret 4; the eax is Kill's result) */
uint32_t CC_THISCALL S4R_FlyingEntityBuckets_RemoveCountedAndKill(game::simulation::FlyingEntityBuckets *self, uint32_t id)
{
    const uint32_t result = self->RemoveCountedAndKill(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* game/simulation/FlyingEntityBuckets.cpp - game::simulation::FlyingEntityBuckets (see FlyingEntityBuckets.hpp): the flying entities by owner and
   sub-kind, the object at 0x732BC0 (18 heads at +4 and 18 counts at +0x4C). The name is a guess from the use; the save writes it as the
   flying entities chunk.
   `FindNearest` (0x46F4C0, thiscall, five arguments owner, sub, x, y, mask; ret 0x14): the nearest object of the bucket owner + 2 * sub by
   game::map::HexDistance, taken when the flags word at +0x50 has a bit of the mask (or the mask is 0); it returns its id or 0. Kept: no null
   check on the object table entry. The counterparts 0x46F540 (count down and remove) and 0x46F440 are not rebuilt.
   Checked: checkrets 0 mismatches; romans1 seed trace identical on every compared line with the hook left out (6 compared; the trace line
   count varies between runs). random-map.ps1 runs through. Not logged in a test run. */
#include "game/cheats/PlayerManacoptersFlag.hpp"
#include "s4.h"
#include "game/simulation/FlyingEntityBuckets.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/objects/CManakopter.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/map/HexDistance.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/ai/CAIMain.hpp"

namespace game {
namespace simulation {

/* 0x46F4C0 (thiscall, five stack arguments: owner, sub, x, y, mask; ret 0x14). See the header. */
int FlyingEntityBuckets::FindNearest(int owner, int sub, int x, int y, unsigned mask)
{
    int result = 0;
    unsigned bestDistance = 0xFFFFFFFFu;
    int id = static_cast<int>(heads[sub + 2 * owner]);
    if (id == 0)
        return 0;
    do {
        MovingEntity *object = static_cast<MovingEntity *>(CObjectList::Instance()[id]);
        const uint32_t pos = static_cast<uint32_t>(static_cast<int>(object->pos));
        const int objX = static_cast<int>(pos & 0xFFFF);
        const int objY = static_cast<int>(static_cast<int16_t>(pos >> 16));
        const unsigned distance = static_cast<unsigned>(game::map::HexDistance(x - objX, y - objY));
        if (distance < bestDistance) {
            const int flags = static_cast<int16_t>(reinterpret_cast<const IFlyingEntity *>(object)->flags);
            if (mask == 0 || (static_cast<int>(mask) & flags) != 0) {
                bestDistance = distance;
                result = id;
            }
        }
        id = object->nextListId;
    } while (id != 0);
    return result;
}

#if S4R_PLAYER_MANACOPTERS
/* not in the original: see the header */
bool FlyingEntityBuckets::IsNear(int sub, int x, int y, int distance)
{
    /* owner 0 (none) and the players 1 to 8, each with two sub-kinds */
    constexpr int kOwnerSlots = sizeof(heads) / sizeof(heads[0]) / 2;
    for (int owner = 0; owner < kOwnerSlots; ++owner) {
        for (uint32_t id = heads[sub + 2 * owner]; id != 0;) {
            const MovingEntity *object = static_cast<MovingEntity *>(CObjectList::Instance()[id]);
            if (game::map::HexDistance(object->pos.X() - x, object->pos.Y() - y) < distance)
                return true;
            id = object->nextListId;
        }
    }
    return false;
}
#endif

/* 0x46F280 (thiscall, five stack arguments: kind, lo, hi, owner, flag; ret 0x14; returns al). See the header. The ids come from
   CObjectList::AllocId (rebuilt, member); CManakopter::Construct (0x46F6C0) is rebuilt; Insert (0x46F3F0) is rebuilt; the AI manager's slot 11
   (0x2C) takes the event with (0x14, owner, id, 0). */
bool FlyingEntityBuckets::Spawn(int kind, uint32_t lo, uint32_t hi, int owner, uint8_t flag)
{
    const int32_t id = CObjectList::Instance().AllocId();
    if (kind != 1)
        return false;

    /* 0x5B0242: operator new (cdecl, one argument: the byte count) */
    void *const block = msvc6::OperatorNew(0x94u);
    if (block != nullptr)
        static_cast<CManakopter *>(block)->Construct(id, lo, hi, static_cast<uint32_t>(owner));
    lastSpawnedId = static_cast<uint32_t>(id);
    Insert(owner, 1, static_cast<uint32_t>(id));
    counts[1 + 2 * owner] += 1;
    if (flag != 0) {
        game::ai::CAIMain *const ai = game::ai::CAIMain::Current();
        ai->CallEvent(0x14, owner, id, 0);
    }
    return true;
}

/* 0x46F3F0 (thiscall, three stack arguments: owner, sub, id; ret 0xC). See the header. */
void FlyingEntityBuckets::Insert(int owner, int sub, uint32_t id)
{
    MovingEntity *object = static_cast<MovingEntity *>(CObjectList::Instance()[id]);
    object->previousListId = 0;

    uint32_t &head = heads[sub + 2 * owner];
    const uint32_t oldHead = head;
    if (oldHead != 0) {
        static_cast<MovingEntity *>(CObjectList::Instance()[oldHead])->previousListId = static_cast<uint16_t>(id);
    }
    object->nextListId = static_cast<uint16_t>(oldHead);
    head = id;
}

/* 0x46F440 (thiscall, three stack arguments: owner, sub, id; ret 0xC). See the header. */
void FlyingEntityBuckets::Remove(int owner, int sub, uint32_t id)
{
    MovingEntity *object = static_cast<MovingEntity *>(CObjectList::Instance()[id]);
    const uint16_t prev = object->previousListId;
    const uint16_t next = object->nextListId;

    if (prev != 0) {
        static_cast<MovingEntity *>(CObjectList::Instance()[prev])->nextListId = next;
    } else {
        heads[sub + 2 * owner] = next;
    }

    if (next != 0) {
        static_cast<MovingEntity *>(CObjectList::Instance()[next])->previousListId = prev;
    }

    object->nextListId = 0;
    object->previousListId = 0;
}

/* 0x46F540 (thiscall, one stack argument: the id; ret 4). See the header. */
void FlyingEntityBuckets::RemoveCounted(uint32_t id)
{
    const ObjectBase *object = CObjectList::Instance()[id];
    const int owner = object->Player();
    const int sub = object->type;
    counts[sub + 2 * owner] -= 1;
    Remove(owner, sub, id);
}

/* 0x46EDE0 (thiscall, no arguments; ret 0): the heads and the counts of the 18 buckets are set to zero (the dword at +0 is
   not written). */
void FlyingEntityBuckets::ClearBuckets()
{
    __builtin_memset(heads, 0, sizeof(heads));
    __builtin_memset(counts, 0, sizeof(counts));
}

/* 0x46EDC0 (cdecl, no arguments; ret 0): the global list at 0x732BC0 is cleared (ClearBuckets) and returned in eax. */
FlyingEntityBuckets *FlyingEntityBuckets::ClearGlobal()
{
    FlyingEntityBuckets *list = &FlyingEntityBuckets::Instance();
    list->ClearBuckets();
    return list;
}

}
}

/* hook entry: 0x46EDE0 (see FlyingEntityBuckets::ClearBuckets) */
void CC_THISCALL S4R_FlyingEntityBuckets_ClearBuckets(game::simulation::FlyingEntityBuckets *self)
{
    self->ClearBuckets();
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x46EDC0 (see FlyingEntityBuckets::ClearGlobal) */
game::simulation::FlyingEntityBuckets *CC_CDECL S4R_FlyingEntityBuckets_ClearGlobal()
{
    game::simulation::FlyingEntityBuckets *list = game::simulation::FlyingEntityBuckets::ClearGlobal();
    S4R_NO_TAIL_JUMP();
    return list;
}

/* hook entry: 0x46F3F0 (see FlyingEntityBuckets::Insert) */
void CC_THISCALL S4R_FlyingEntityBuckets_Insert(game::simulation::FlyingEntityBuckets *self, int owner, int sub, uint32_t id)
{
    self->Insert(owner, sub, id);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x46F440 (see FlyingEntityBuckets::Remove) */
void CC_THISCALL S4R_FlyingEntityBuckets_Remove(game::simulation::FlyingEntityBuckets *self, int owner, int sub, uint32_t id)
{
    self->Remove(owner, sub, id);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x46F540 (see FlyingEntityBuckets::RemoveCounted) */
void CC_THISCALL S4R_FlyingEntityBuckets_RemoveCounted(game::simulation::FlyingEntityBuckets *self, uint32_t id)
{
    self->RemoveCounted(id);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x46F4C0 (see FlyingEntityBuckets::FindNearest) */
int CC_THISCALL S4R_FlyingEntityBuckets_FindNearest(game::simulation::FlyingEntityBuckets *self, int owner, int sub, int x, int y,
                                                    unsigned mask)
{
    const int result = self->FindNearest(owner, sub, x, y, mask);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x46F280 (thiscall, five stack arguments; ret 0x14): returns al */
uint8_t CC_THISCALL S4R_FlyingEntityBuckets_Spawn(game::simulation::FlyingEntityBuckets *self, int kind, uint32_t lo, uint32_t hi,
                                                  int owner, uint8_t flag)
{
    return self->Spawn(kind, lo, hi, owner, flag) ? 1 : 0;
}

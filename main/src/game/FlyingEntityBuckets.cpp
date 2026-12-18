/* game/FlyingEntityBuckets.cpp - the flying entities by owner and sub-kind (see FlyingEntityBuckets.hpp) */
#include "s4.h"
#include "game/FlyingEntityBuckets.hpp"
#include "game/CObjectList.hpp"
#include "game/map/HexDistance.hpp"
#include "game/objects/ObjectBase.hpp"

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
        ObjectBase *object = CObjectList::Instance()[id];
        const uint32_t pos = static_cast<uint32_t>(static_cast<int>(object->pos));
        const int objX = static_cast<int>(pos & 0xFFFF);
        const int objY = static_cast<int>(static_cast<int16_t>(pos >> 16));
        const unsigned distance = static_cast<unsigned>(game::map::HexDistance(x - objX, y - objY));
        if (distance < bestDistance) {
            const int flags = *reinterpret_cast<const int16_t *>(reinterpret_cast<const uint8_t *>(object) + 0x50);
            if (mask == 0 || (static_cast<int>(mask) & flags) != 0) {
                bestDistance = distance;
                result = id;
            }
        }
        id = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(object) + 0x2A);
    } while (id != 0);
    return result;
}

/* 0x46F440 (thiscall, three stack arguments: owner, sub, id; ret 0xC). See the header. */
void FlyingEntityBuckets::Remove(int owner, int sub, uint32_t id)
{
    uint8_t *object = reinterpret_cast<uint8_t *>(CObjectList::Instance()[id]);
    const uint16_t prev = *reinterpret_cast<const uint16_t *>(object + 0x28);
    const uint16_t next = *reinterpret_cast<const uint16_t *>(object + 0x2A);

    if (prev != 0) {
        uint8_t *prevObject = reinterpret_cast<uint8_t *>(CObjectList::Instance()[prev]);
        *reinterpret_cast<uint16_t *>(prevObject + 0x2A) = next;
    } else {
        heads[sub + 2 * owner] = next;
    }

    if (next != 0) {
        uint8_t *nextObject = reinterpret_cast<uint8_t *>(CObjectList::Instance()[next]);
        *reinterpret_cast<uint16_t *>(nextObject + 0x28) = prev;
    }

    *reinterpret_cast<uint16_t *>(object + 0x2A) = 0;
    *reinterpret_cast<uint16_t *>(object + 0x28) = 0;
}

/* 0x46F540 (thiscall, one stack argument: the id; ret 4). See the header. */
void FlyingEntityBuckets::RemoveCounted(uint32_t id)
{
    const uint8_t *object = reinterpret_cast<const uint8_t *>(CObjectList::Instance()[id]);
    const int owner = object[0x20] >> 4;
    const int sub = *reinterpret_cast<const uint16_t *>(object + 0x0C);
    counts[sub + 2 * owner] -= 1;
    Remove(owner, sub, id);
}

}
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

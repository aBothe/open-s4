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

}
}

/* hook entry: 0x46F4C0 (see FlyingEntityBuckets::FindNearest) */
int CC_THISCALL S4R_FlyingEntityBuckets_FindNearest(game::simulation::FlyingEntityBuckets *self, int owner, int sub, int x, int y,
                                                    unsigned mask)
{
    const int result = self->FindNearest(owner, sub, x, y, mask);
    S4R_NO_TAIL_JUMP();
    return result;
}

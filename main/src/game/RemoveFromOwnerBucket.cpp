/* game/RemoveFromOwnerBucket.cpp - see the header (0x46C3A0 and 0x4B96D0). */
#include "msvc6.h"
#include "game/BucketUnlink.hpp"
#include "game/RemoveFromOwnerBucket.hpp"
#include "game/CObjectList.hpp"

namespace game::simulation {

namespace {

uint8_t *ObjectAt(uint32_t id)
{
    return reinterpret_cast<uint8_t *>(CObjectList::Instance()[id]);
}

}

/* 0x4B96D0 (thiscall, three stack arguments; ret 0xC) */
void SubtractStatTable5(void *stat, int player, uint32_t kind, int amount)
{
    uint8_t *block = static_cast<uint8_t *>(stat) + 0x1128u * static_cast<uint32_t>(player);
    int32_t *count = reinterpret_cast<int32_t *>(block + 0xB68 + 4 * kind);
    int32_t taken = amount;
    if (*count < taken)
        taken = *count;
    *count -= taken;
    *reinterpret_cast<int32_t *>(block + 0xB80) -= taken;
}

/* 0x46C3A0 (thiscall, one stack argument; ret 4) */
void RemoveFromOwnerBucket(void *self, uint32_t id)
{
    uint8_t *obj = ObjectAt(id);
    const uint32_t owner = obj[0x20] >> 4;
    const uint32_t kind = *reinterpret_cast<uint16_t *>(obj + 0x0C);

    UnlinkFromBucket(self, owner, kind, id);

    const uint32_t field14 = *reinterpret_cast<uint32_t *>(obj + 0x14);
    uint32_t weight = 2;
    if ((field14 & 0x1000000u) != 0)
        weight = 1;
    else if ((field14 & 0x2000000u) == 0 && (field14 & 0x100000u) != 0)
        weight = 1;

    const uint32_t index = 3 * (kind + 6 * owner) + weight;
    uint16_t *counter = reinterpret_cast<uint16_t *>(static_cast<uint8_t *>(self) + 0x1C) + index;
    if (*counter != 0)
        *counter -= 1;

    SubtractStatTable5(reinterpret_cast<void *>(0x00795938), static_cast<int>(owner), kind, 1);
}

}

CC_THISCALL void S4R_SubtractStatTable5(void *self, int player, uint32_t kind, int amount)
{
    game::simulation::SubtractStatTable5(self, player, kind, amount);
}

CC_THISCALL void S4R_RemoveFromOwnerBucket(void *self, uint32_t id)
{
    game::simulation::RemoveFromOwnerBucket(self, id);
    S4R_NO_TAIL_JUMP();
}

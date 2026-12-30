/**
 * @file RemoveFromOwnerBucket.cpp
 * @brief game::simulation::RemoveFromOwnerBucket (0x46C3A0) and SubtractStatTable5 (0x4B96D0)
 * @details
 *   RemoveFromOwnerBucket (0x46C3A0, thiscall, one argument: the object id; ret 4) unlinks the object from its owner's
 *   bucket (UnlinkFromBucket, 0x46C480). It takes one off the owner's uint16 counter at +0x1C (index 3 * (kind + 6 *
 *   owner) + weight, saturating at zero; weight 1 or 2 from field14 bits 0x1000000, 0x2000000, 0x100000), and takes one
 *   off the statistic (SubtractStatTable5).
 *   SubtractStatTable5 (0x4B96D0, thiscall on the statistic at 0x795938, ret 0xC): the count of (player, kind) at
 *   block + 0xB68 + 4 * kind and the total at block + 0xB80 (block = stat + 0x1128 * player); no more than the count is
 *   taken. Names are by table offset. The total at +0xB80 lies inside the kind range of this table (kind 6); the game uses
 *   it that way, and it is kept as is.
 *   Verification: checkrets 0 mismatches; romans1 identical (6 of 6, hook on vs off); random-map runs through. Verified by
 *   reading and the gates; the removal may not run in romans1.
 */
#include "game/simulation/OwnerTables.hpp"
#include "msvc6.h"
#include "game/simulation/BucketUnlink.hpp"
#include "game/simulation/RemoveFromOwnerBucket.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/statistics/CStatistic.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

namespace {

ObjectBase *ObjectAt(uint32_t id)
{
    return CObjectList::Instance()[id];
}

}

/* 0x4B96D0 (thiscall, three stack arguments; ret 0xC) */
void SubtractStatTable5(void *stat, int player, uint32_t kind, int amount)
{
    game::statistics::StatisticPlayerRecord &record = static_cast<game::statistics::CStatistic *>(stat)->players[player];
    int32_t *count = record.tableB68 + kind;
    int32_t taken = amount;
    if (*count < taken)
        taken = *count;
    *count -= taken;
    record.tableB68Total -= static_cast<uint32_t>(taken);
}

/* 0x46C3A0 (thiscall, one stack argument; ret 4) */
void RemoveFromOwnerBucket(void *self, uint32_t id)
{
    ObjectBase *obj = ObjectAt(id);
    const uint32_t owner = obj->Player();
    const uint32_t kind = obj->type;

    UnlinkFromBucket(self, owner, kind, id);

    uint32_t weight = 2;
    if (obj->HasFlag(ObjectFlags::UnderConstruction))
        weight = 1;
    else if (obj->HasNoFlag(ObjectFlags::Bit25) && obj->HasFlag(ObjectFlags::SettlerTask))
        weight = 1;

    const uint32_t index = 3 * (kind + 6 * owner) + weight;
    uint16_t *counter = static_cast<OwnerTables *>(self)->counters + index;
    if (*counter != 0)
        *counter -= 1;

    SubtractStatTable5(&game::statistics::CStatistic::Instance(), static_cast<int>(owner), kind, 1);
}

/* 0x46BCD0 (thiscall, no arguments; ret 0; eax is 0 on return and no caller reads it): clears the tables of the object at
 * self (the global at 0x731EF8, whose first member is the block pool): the dword at +0x18, the uint16 counters at +0x1C
 * (162 words = 0x144 bytes, the array of RemoveFromOwnerBucket) and the 27 dwords at +0x160 (0x6C bytes; their meaning is
 * not known). Names are by offset. */
void ClearOwnerTables(void *self)
{
    OwnerTables *const tables = static_cast<OwnerTables *>(self);
    tables->counter18 = 0;
    __builtin_memset(tables->counters, 0, sizeof(tables->counters));
    __builtin_memset(tables->bucketHeads, 0, sizeof(tables->bucketHeads));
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

CC_THISCALL void S4R_ClearOwnerTables(void *self)
{
    game::simulation::ClearOwnerTables(self);
    S4R_NO_TAIL_JUMP();
}

/* game/tasks/KeyPairCount.cpp - KeyPairCount (0x43D330, thiscall, two arguments: value and flag; ret 8): the number of 12-byte records of
   the owner table (begin +0x2A0, end +0x2A4; zero for an empty table) whose dword +4 equals the value and whose byte +8 equals the flag.
   The record count is (end - begin) / 12 (signed). Callers are in 0x440920 (not rebuilt yet). Checked: checkrets 0 mismatches;
   romans1 identical (6 compared lines); random-map runs through. */
#include "msvc6.h"
#include "game/tasks/KeyPairCount.hpp"
#include "game/roles/buildings/CTradingBuildingRole.hpp"

namespace game::tasks {

/* 0x43D330 (thiscall, two arguments; ret 8) */
int32_t KeyPairCount(void *self, uint32_t value, uint32_t flag)
{
    using game::roles::buildings::CTradingBuildingRole;
    const CTradingBuildingRole &role = *static_cast<const CTradingBuildingRole *>(self);
    const CTradingBuildingRole::Entry2A0 *begin = role.entries2A0;
    if (begin == nullptr)
        return 0;
    const int32_t records = static_cast<int32_t>(role.entries2A4 - begin);

    int32_t count = 0;
    for (int32_t i = 0; i < records; ++i)
    {
        const CTradingBuildingRole::Entry2A0 &record = begin[i];
        if (static_cast<uint32_t>(record.kind) == value
            && record.flag8 == static_cast<uint8_t>(flag))
            ++count;
    }
    return count;
}

}

CC_THISCALL int32_t S4R_KeyPairCount(void *self, unsigned value, unsigned flag)
{
    return game::tasks::KeyPairCount(self, value, flag);
}

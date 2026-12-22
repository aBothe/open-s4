/* game/tasks/KeyPairCount.cpp - KeyPairCount (0x43D330, thiscall, two arguments: value and flag; ret 8): the number of 12-byte records of
   the owner table (begin +0x2A0, end +0x2A4; zero for an empty table) whose dword +4 equals the value and whose byte +8 equals the flag.
   The record count is (end - begin) / 12 (signed). Callers are in 0x440920 (not rebuilt yet). Checked: checkrets 0 mismatches;
   romans1 identical (6 compared lines); random-map runs through. */
#include "s4.h"
#include "game/tasks/KeyPairCount.hpp"

namespace game::tasks {

/* 0x43D330 (thiscall, two arguments; ret 8) */
int32_t KeyPairCount(void *self, uint32_t value, uint32_t flag)
{
    uint8_t *s = static_cast<uint8_t *>(self);
    const uint8_t *begin = *reinterpret_cast<const uint8_t *const *>(s + 0x2A0);
    if (begin == nullptr)
        return 0;
    const uint8_t *end = *reinterpret_cast<const uint8_t *const *>(s + 0x2A4);
    const int32_t records = static_cast<int32_t>(end - begin) / 12;

    int32_t count = 0;
    for (int32_t i = 0; i < records; ++i)
    {
        const uint8_t *record = begin + 12 * i;
        if (*reinterpret_cast<const uint32_t *>(record + 4) == value
            && *(record + 8) == static_cast<uint8_t>(flag))
            ++count;
    }
    return count;
}

}

CC_THISCALL int32_t S4R_KeyPairCount(void *self, unsigned value, unsigned flag)
{
    return game::tasks::KeyPairCount(self, value, flag);
}

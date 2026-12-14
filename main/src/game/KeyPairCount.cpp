/* game/KeyPairCount.cpp - 0x43D330 (see the header). The table is read from the owner: begin at +0x2A0 (zero when empty) and
   end at +0x2A4; the record count is (end - begin) / 12 (signed). */
#include "s4.h"
#include "game/KeyPairCount.hpp"

namespace game::simulation {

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
    return game::simulation::KeyPairCount(self, value, flag);
}

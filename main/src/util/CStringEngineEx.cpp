/**
 * @file CStringEngineEx.cpp
 * @brief CStringEngineEx (lookup 0x4F5620)
 */

#include "s4.h"
#include "util/CStringEngineEx.hpp"

/* 0x4F5620 (thiscall, one argument: the id; ret 4; slot 1). An id outside 0..0xEFB, a missing table or a null entry gives the empty
   string at 0x7D20B4. */
const char *CStringEngineEx::Lookup(int32_t index)
{
    if (table == nullptr || index < 0 || index >= 0xEFC) {
        return EmptyString();
    }
    const char *entry = table[index];
    if (entry == nullptr) {
        return EmptyString();
    }
    return entry;
}

const char *CC_THISCALL S4R_CStringEngineEx_Lookup(CStringEngineEx *self, int32_t index)
{
    const char *result = self->Lookup(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

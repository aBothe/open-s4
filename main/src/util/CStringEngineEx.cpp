/**
 * @file CStringEngineEx.cpp
 * @brief CStringEngineEx (lookup 0x4F5620, destructor body 0x4F5030)
 */

#include "msvc6.h"
#include "util/CStringEngineEx.hpp"

namespace util {

/* 0x4F5620 (thiscall, one argument: the id; ret 4; slot 1). An id outside 0..0xEFB, a missing table or a null entry gives the
   empty string at 0x7D20B4. */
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

/* 0x4F5030 (the destructor body): the strings are freed with the game's operator delete (0x5AFEF6), the table last */
CStringEngineEx::~CStringEngineEx()
{
    if (table != nullptr) {
        const int32_t entryCount = 0xEFC;
        for (int32_t i = 0; i < entryCount; ++i) {
            if (table[i] != nullptr) {
                msvc6::OperatorDelete(table[i]);
                table[i] = nullptr;
            }
        }
        msvc6::OperatorDelete(table);
        table = nullptr;
    }
}

}

const char *CC_THISCALL S4R_CStringEngineEx_Lookup(util::CStringEngineEx *self, int32_t index)
{
    const char *result = self->util::CStringEngineEx::Lookup(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* util/SignedOrderCodeTable_Sweep11.cpp - SignedOrderCodeByte (0x51BA90), see SignedOrderCodeTable_Sweep11.hpp. */
#include "msvc6.h"
#include "util/SignedOrderCodeTable_Sweep11.hpp"

namespace util {

/* 0x51BA90 (cdecl, two stack arguments a, b; plain ret; returns eax) */
uint32_t SignedOrderCodeByte(int32_t a, int32_t b)
{
    const uint32_t index = (b < 0 ? 4u : 0u) + (a <= 0 ? 2u : 0u) + (a <= b ? 1u : 0u);
    /* 0x5F7FF8 of the original */
    static constexpr uint8_t codes[8] = {0, 1, 2, 2, 5, 5, 4, 3};
    return codes[index];
}

}

/* 0x51BA90 (cdecl, two stack arguments; plain ret; returns eax) */
uint32_t CC_CDECL S4R_SignedOrderCodeByte_51BA90(int32_t a, int32_t b)
{
    uint32_t result = util::SignedOrderCodeByte(a, b);
    S4R_NO_TAIL_JUMP();
    return result;
}

/*
 * EcoLimitSlots.cpp - StoreLimitSlot (0x19809C90, see EcoLimitSlots.hpp). The listing is a jump table on the selector (cmp 5,
 * ja to the ret) with six stores; the table rows are 0x198182D0 + 4 * row.
 */
#include "msvc6.h"
#include "engine/economyai/support/EcoLimitSlots.hpp"

namespace engine {
namespace economyai {

namespace {

constexpr uintptr_t kLimitTableAddress = 0x198182D0u;
constexpr uint32_t kLimitRowCount = 6;

/* the row written for each selector of the jump table at 0x19809CEC: 0 to 3 are the rows 0 to 3, 4 and 5 are the rows 10 and 11 */
constexpr uint32_t kLimitRowOfSelector[kLimitRowCount] = {0, 1, 2, 3, 10, 11};

} /* namespace */

/* 0x19809C90 (stdcall, three arguments: ignored, selector, value; ret 0xC). */
void StoreLimitSlot(uint32_t selector, int32_t value)
{
    if (selector >= kLimitRowCount)
        return;
    GAME_VAR(int32_t, kLimitTableAddress + kLimitRowOfSelector[selector] * 4u) = value;
}

/* 0x19809C90 thunk */
void CC_STDCALL S4R_EcoLimitSlots_StoreLimitSlot(int32_t ignoredArgument, uint32_t selector, int32_t value)
{
    (void)ignoredArgument;
    StoreLimitSlot(selector, value);
    S4R_NO_TAIL_JUMP();
}

} /* namespace economyai */
} /* namespace engine */

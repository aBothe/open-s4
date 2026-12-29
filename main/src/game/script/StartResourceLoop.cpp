/*
 * StartResourceLoop.cpp - the start resource loop of 0x4B2800. The object is passed as the argument (stdcall); its class is not
 * named, so the fields are read by offset here. The calls are the rebuilt CGameScriptManager::StartResources (0x47DB80).
 */
#include "msvc6.h"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/StartResourceLoop.hpp"

namespace game::script {

/* the object's fields as the original reads them (the owner is not named) */
#define RESOURCE_LOOP_STATE_OFFSET   0x24u  /* int: the loop runs only when this is 1 */
#define RESOURCE_LOOP_LEVEL_OFFSET   0x28u  /* int: the level argument of StartResources */
#define RESOURCE_LOOP_COUNT_OFFSET   0x58u  /* uint32: the loop count, read again after each call */
#define RESOURCE_LOOP_VALUE_OFFSET   0x5Cu  /* dword per index: 0 skips, 1 gives 0, n gives n - 1 */
#define RESOURCE_LOOP_FIRST_OFFSET   0xECu  /* dword per index: the first number */
#define RESOURCE_LOOP_SECOND_OFFSET  0x110u /* dword per index: the second number */

/* the dword at byte offset `offset` of the object */
static uint32_t LoopDword(const uint8_t *self, uint32_t offset)
{
    return *reinterpret_cast<const uint32_t *>(self + offset);
}

}

/* 0x4B2800 (stdcall, one argument; ret 4). The original reloads the count from the object after each call, and reads the level,
   the two numbers and the value before it; the same here. Index i + 1 is the third number, the value the fourth argument. */
void CC_STDCALL S4R_StartResourceLoop_4B2800(void *selfPtr)
{
    using namespace game::script;
    const uint8_t *const self = static_cast<const uint8_t *>(selfPtr);
    if (LoopDword(self, RESOURCE_LOOP_STATE_OFFSET) != 1u)
        return;

    for (uint32_t i = 0; i < LoopDword(self, RESOURCE_LOOP_COUNT_OFFSET); ++i) {
        const uint32_t slotOffset = 4u * i;
        const uint32_t value = LoopDword(self, RESOURCE_LOOP_VALUE_OFFSET + slotOffset);
        if (value == 0u)
            continue;
        const uint32_t fourth = (value == 1u) ? 0u : value - 1u;
        const auto level = static_cast<::game::StartResourceLevel>(LoopDword(self, RESOURCE_LOOP_LEVEL_OFFSET));
        const int first = static_cast<int>(LoopDword(self, RESOURCE_LOOP_FIRST_OFFSET + slotOffset));
        const int second = static_cast<int>(LoopDword(self, RESOURCE_LOOP_SECOND_OFFSET + slotOffset));
        CGameScriptManager::OfGameRun()->StartResources(level, first, second, static_cast<int>(i + 1u), static_cast<int>(fourth));
    }
}

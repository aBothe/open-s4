/**
 * @file RecordCallAtIndex.cpp
 * @brief game::unnamed::CallRecordAt (RecordCallAtIndex.hpp): one thiscall into a 68-byte record of an array.
 */
#include "s4.h"
#include "game/unnamed/RecordCallAtIndex.hpp"
#include "game/script/SScriptHandlers.hpp"

namespace {

using RecordMethod = uint32_t(CC_THISCALL *)(void *record, uint32_t argument);

/* listing: edx = index * 16 + index = index * 17; ecx = this + edx * 4 + 0x1C  ->  this + 0x1C + index * 68 */
constexpr uintptr_t kRecordArrayOffset = 0x1C;
constexpr uintptr_t kRecordStride = 68;

} /* namespace */

namespace game::unnamed {

uint32_t CallRecordAt(void *self, uint32_t argument, uint32_t index, uintptr_t calleeAddress)
{
    uint8_t *record = static_cast<uint8_t *>(self) + kRecordArrayOffset + static_cast<uintptr_t>(index) * kRecordStride;
    return reinterpret_cast<RecordMethod>(calleeAddress)(record, argument);
}

} /* namespace game::unnamed */

/* 0x47E280: push [esp+4] (argument); eax = [esp+0xC] (index); call 0x47D620 with ecx = record; ret 8 */
uint32_t CC_THISCALL S4R_RecordCallAtIndex_47E280(void *self, uint32_t argument, uint32_t index)
{
    const uint32_t result = game::unnamed::CallRecordAt(self, argument, index, reinterpret_cast<uintptr_t>(&S4R_SScriptHandlers_Add)); /* 0x47D620 */
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x47E2A0: the same with 0x47D690 */
uint32_t CC_THISCALL S4R_RecordCallAtIndex_47E2A0(void *self, uint32_t argument, uint32_t index)
{
    const uint32_t result = game::unnamed::CallRecordAt(self, argument, index, reinterpret_cast<uintptr_t>(&S4R_SScriptHandlers_Remove)); /* 0x47D690 */
    S4R_NO_TAIL_JUMP();
    return result;
}

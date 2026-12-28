/* game/unnamed/RecordCallAtIndex.hpp - calls a method of one 68-byte record of an array inside an object (no class is known for
 * the object; the name describes the code). The originals 0x47E280 and 0x47E2A0 (thiscall, two stack arguments: argument, index;
 * ret 8; eax is the callee's result, returned unchanged). The record is this + 0x1C + index * 68. 0x47E280 calls 0x47D620 and
 * 0x47E2A0 calls 0x47D690 (both thiscall with the record in ecx and one stack argument; ret 4). Their differences are only the
 * callee. */
#ifndef S4R_GAME_UNNAMED_RECORDCALLATINDEX_HPP
#define S4R_GAME_UNNAMED_RECORDCALLATINDEX_HPP

#include "msvc6.h"

namespace game::unnamed {

uint32_t CallRecordAt(void *self, uint32_t argument, uint32_t index, uintptr_t calleeAddress);

} /* namespace game::unnamed */

/* hook entries (thiscall, two stack arguments; ret 8; eax from the callee) */
uint32_t CC_THISCALL S4R_RecordCallAtIndex_47E280(void *self, uint32_t argument, uint32_t index); /* 0x47E280 */
uint32_t CC_THISCALL S4R_RecordCallAtIndex_47E2A0(void *self, uint32_t argument, uint32_t index); /* 0x47E2A0 */

#endif

/* game/unnamed/IndexedElementCall.hpp - looks up a pointer in a table inside an object and calls a method of it (no class is known for
 * the object or the element; the names describe the code). The originals 0x4A0980 and 0x4A09A0 (thiscall, three stack arguments: index,
 * second, third; ret 0xc). The table is this + 0x14 with dword entries indexed by index. When the entry is null the function returns
 * index in eax and calls nothing; otherwise it calls 0x49A730 (4A0980) or 0x49A9C0 (4A09A0) with the entry in ecx, and the second and third
 * arguments on the stack (thiscall, two stack arguments, ret 8), and returns the callee's eax. */
#ifndef S4R_GAME_UNNAMED_INDEXEDELEMENTCALL_HPP
#define S4R_GAME_UNNAMED_INDEXEDELEMENTCALL_HPP

#include "msvc6.h"

namespace game::unnamed {

uint32_t CallIndexedElement(void *self, uint32_t index, uint32_t secondArgument, uint32_t thirdArgument, uintptr_t calleeAddress);

} /* namespace game::unnamed */

/* hook entries (thiscall, three stack arguments; ret 0xc) */
uint32_t CC_THISCALL S4R_IndexedElementCall_4A0980(void *self, uint32_t index, uint32_t secondArgument, uint32_t thirdArgument); /* 0x4A0980 */
uint32_t CC_THISCALL S4R_IndexedElementCall_4A09A0(void *self, uint32_t index, uint32_t secondArgument, uint32_t thirdArgument); /* 0x4A09A0 */

#endif

/* WorldConstants.hpp - small lookups of the world functions (0x418000-0x423FFF) that return a constant or one byte of a
 * table. Free functions: no class owns them yet. */
#ifndef S4E_WORLD_WORLDCONSTANTS_HPP
#define S4E_WORLD_WORLDCONSTANTS_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace world {

/* 0x41DCF0 (cdecl, no arguments; ret; returns al only, the callers read al). Returns the constant 0x19. */
uint8_t CC_CDECL S4R_ConstantByte19();

/* 0x41B460 (fastcall: ecx is the index; ret; returns al only). Returns byte 1 of entry `index` of the dword table
 * at the pointer in global 0x48DB1C (stride 4). The index is not checked. */
uint32_t CC_FASTCALL S4R_ByteTableEntry(uint32_t index);

} // namespace world
} // namespace editor

#endif

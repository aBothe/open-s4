/* WorldConstants.cpp - 0x41DCF0 and 0x41B460 (see WorldConstants.hpp). */
#include "world/WorldConstants.hpp"

#include "world/WorldGlobals.hpp"

namespace editor {
namespace world {

/* 0x41DCF0 (cdecl, no arguments; ret; returns al only). */
uint8_t CC_CDECL S4R_ConstantByte19() { return 0x19; }

/* 0x41B460 (fastcall, ecx = index; ret; the whole of eax is the byte). mov edx,[0x48DB1C]; mov al,[edx+ecx*4+1]. */
uint32_t CC_FASTCALL S4R_ByteTableEntry(uint32_t index) {
    uint8_t *table = ByteTableBase();
    return table[index * 4u + 1u];
}

} // namespace world
} // namespace editor

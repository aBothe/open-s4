/* game/map/CellProperty_OwningPlayer_Sweep12.cpp - 0x402F70 (fastcall: the cell index in ecx; plain ret; returns the owning player,
 * eax & 0xF). The original reads the word of the cell in the territory table (pointer at 0x9A4124, one word per cell), then the
 * low nibble of the dword at the start of the 20-byte tile record that word selects (0x9040F8 + 20 * word). It is the index form of
 * CellProperty::OwnerId (0x580EC0, which takes x and y). Listing (whole function):
 *   mov edx, [0x9A4124]; xor eax, eax; mov ax, [edx + ecx*2]; lea eax, [eax + eax*4]; mov eax, [eax*4 + 0x9040F8]; and eax, 0xF; ret */
#include "s4.h"
#include "msvc6.h"
#include "game/map/CellProperty.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"

namespace game {
namespace map {

uint32_t CellProperty::OwningPlayerOfCell(uint32_t cell)
{
    return TileRecord::At(Landscape::Get().TerritoryIndex()[cell]).OwningPlayer();
}

}
}

/* 0x402F70 (fastcall; ret 0); the thunk is declared at global scope in CellProperty.hpp */
uint32_t CC_FASTCALL S4R_CellProperty_OwningPlayerOfCell(uint32_t cell)
{
    const uint32_t owningPlayer = game::map::CellProperty::OwningPlayerOfCell(cell);
    S4R_NO_TAIL_JUMP();
    return owningPlayer;
}

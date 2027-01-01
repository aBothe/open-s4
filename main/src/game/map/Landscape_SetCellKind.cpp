/*
 * Landscape_SetCellKind.cpp - Landscape::SetCellKind, original 0x401BD0 (cdecl, two stack arguments, ret 0). No EH frame.
 */
#include "msvc6.h"
#include "game/map/Landscape.hpp"

namespace game::map {

/* 0x401BD0 (cdecl, two stack arguments: the cell index, then the terrain kind; ret 0). Listing of the original:
     mov eax,[esp+4]; mov ecx,[0x6829A0]; mov edx,[esp+8]
     mov [ecx+eax*4+1],dl                      ; kind byte of the record
     test byte [edx+0x681CF8],0x10; mov ecx,[0x681CF0]; mov bl,[ecx+eax]
     je: and bl,0xFE / jne: or bl,1; mov [ecx+eax],bl   ; bit 0 of the cell flags
     mov cl,[edx+0x681CF8]; test cl,4; mov ecx,[0x681E04]; mov bl,[ecx+eax]
     jbe (bit 0x04 clear): and bl,0xFA; or bl,2 / else: and bl,0xFB; or bl,3; mov [ecx+eax],bl
     cmp edx,0x1C; je: and byte [ecx+eax],0xF8 (the step flags)
     cmp edx,0x1D; jne ret; and byte [ecx+eax],0xF8; ret
   eax keeps the cell index (no instruction writes it after the first load). */
void Landscape::SetCellKind(uint32_t cell, uint32_t kind)
{
    Landscape land = Get();
    const uint8_t kindFlags = KindFlags(kind);

    land.Bytes()[cell * 4 + 1] = static_cast<uint8_t>(kind);

    uint8_t *const cellFlags = land.CellFlags();
    if ((kindFlags & 0x10u) != 0u)
        cellFlags[cell] = static_cast<uint8_t>(cellFlags[cell] | 1u);
    else
        cellFlags[cell] = static_cast<uint8_t>(cellFlags[cell] & 0xFEu);

    uint8_t *const stepFlags = land.StepFlags();
    if ((kindFlags & 0x04u) != 0u)
        stepFlags[cell] = static_cast<uint8_t>((stepFlags[cell] & 0xFBu) | 3u);
    else
        stepFlags[cell] = static_cast<uint8_t>((stepFlags[cell] & 0xFAu) | 2u);

    /* the kinds 0x1C and 0x1D clear the low three bits of the step byte */
    if (kind == 0x1Cu || kind == 0x1Du)
        stepFlags[cell] = static_cast<uint8_t>(stepFlags[cell] & 0xF8u);
}

} /* namespace game::map */

/* the hook entry of Landscape::SetCellKind (0x401BD0, cdecl, two stack arguments; ret 0). The original leaves the cell index in
   eax; the entry returns it, so eax matches the original for any caller that reads it. */
int32_t CC_CDECL S4R_Landscape_SetCellKind(int32_t cell, uint32_t kind)
{
    game::map::Landscape::SetCellKind(static_cast<uint32_t>(cell), kind);
    S4R_NO_TAIL_JUMP();
    return cell;
}

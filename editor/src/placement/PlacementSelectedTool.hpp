/* PlacementSelectedTool.hpp - the paths of 0x4182F0 (places the selected tool on the map) for the tool keys 0x197 to 0x19C,
 * 0x19D to 0x19F and 0x2711 to 0x2713. Handled here (key: path):
 *   0x197 to 0x19C: the random walk over the footprint, then one change of the tool list 8 at the cell (0x197 to 0x199:
 *                   SetValueAt with 6, 7, 8; 0x19A: RandomizeValueAt; 0x19B: IncrementValueAt; 0x19C: DecrementValueAt)
 *   0x19D to 0x19F: scatter goods (the table of the amounts 0x445868, 0x445894, 0x4458C0): ToolEntryList8::Add per kind
 *   0x2711 to 0x2713: scatter settlers (the table of the lanes 0x4458EC): ToolEntryList6::Add per kind
 * Every handled key returns -1 (or eax, 0xFFFFFFFF). The setup of 0x4182F0 that these keys run is in the function (the
 * brush pattern, the footprint with its random draws, the left button cell and the undo mark).
 *
 * Not handled: the other keys of the function. The function must not be called with them (it returns -1 at once).
 * The keys 0xD3 to 0xD6 set a flag in the setup (not needed here: the flag is zero for these keys). */
#pragma once

#include <stdint.h>

namespace editor {
namespace placement {

/* 0x4182F0 for the handled keys (cdecl, nine arguments, the caller pops them, plain ret; returns eax = -1). mapX and mapY are the cell (arguments one and two), toolKey the key (argument three),
 * stateByteB the brush radius (argument four), stateDword the flag of the general keys (argument five), stateByteA the step
 * count of the footprint (argument six), controlFlag the control key flag (argument seven), leftButtonDown the left button
 * state (argument eight) and shiftFlag the shift flag (argument nine; read by no path of the handled keys). */
int32_t PlaceSelectedTool(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                          int32_t stateByteA, int32_t controlFlag, int32_t leftButtonDown, int32_t shiftFlag);

} // namespace placement
} // namespace editor

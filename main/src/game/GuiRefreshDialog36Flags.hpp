/* game/GuiRefreshDialog36Flags.hpp - GUI refresh of dialog 0x36 (the flags of the four option controls 0x346 .. 0x349, the rows of the key
   0xA18130 and the nine player controls 0x6615C0). A free function: the owner is not known, see GuiRefreshDialog36Flags.cpp. */
#ifndef S4R_GUIREFRESHDIALOG36FLAGS_HPP
#define S4R_GUIREFRESHDIALOG36FLAGS_HPP

#include "game/InGameDialogState.hpp"
#include "msvc6.h"

/* 0x5502F0 (cdecl, no arguments; ret 0; no check of the GUI engine). The busy flag 0xA18128 is set and the four flags at 0xA17E58 + 8k
   (k = 0..3) are set to 1. Then rows 1..42 (16-byte records from 0xA17E78; key, ctrlA, ctrlB, value): a row whose rule byte at 0x794B29 + r
   is above 0 clears its flag at 0xA17E58 + 8 * key and gets the rule as its value; a row with the current key (0xA18130) shows ctrlA (with
   the image 0xA1 when bit 2 of the value is set, else the image 0xA0 when the value is 8) when the rule is above 0, else hides it. The controls 0x346 + k are shown when the flag
   k is 0. Then nine player entries (k = 0..8): control 0x6615C0[k] gets the images of the pair at 0x6615E0 + 8 * index (index: the colour of
   player k + 1, CPlayerInfo::colour at 0x7D19F4 + 0x30k) and is selected by the rule byte at 0x794B21 + k, when k is below the player count
   (0x7D207C) and the local player (0x7D2080) is not k + 1; otherwise it is hidden. The busy flag is cleared. */
void CC_CDECL S4R_RefreshDialog36Flags(void);

namespace GuiRefreshDialog36Flags {

/* 0x00A18128 */
inline uint8_t &Dialog36BusyFlag() { return ::game::InGameDialogState::Instance().dialog36Busy; }

} /* namespace GuiRefreshDialog36Flags */

namespace GuiRefreshDialog36Flags {

/* 0x00A18130 */
inline int32_t &Dialog36Key() { return ::game::InGameDialogState::Instance().dialog36Category; }

} /* namespace GuiRefreshDialog36Flags */

#endif

/* game/GuiRefreshDialogCImage.hpp - the image of control 0xA00 of dialog 0xC, chosen by the state kind (0x7B8950). A free function. */
#ifndef S4R_GUIREFRESHDIALOGCIMAGE_HPP
#define S4R_GUIREFRESHDIALOGCIMAGE_HPP

#include "msvc6.h"

/* 0x540B10 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). Otherwise the image of control 0xA00
   of dialog 0xC is set (second image 0): state kind 1 gives 0xFE, 2 gives 0x100, 3 gives 0xFF, any other kind changes nothing. Called by
   the tooltip event of 0x540B80 (see GuiTooltips.cpp). */
void CC_CDECL S4R_RefreshDialogCImage(void);

namespace GuiRefreshDialogCImage {

/* 0x007B8950 */
inline int32_t &StateKind() { return GAME_VAR(int32_t, EXE_ADDRESS(0x007B8950)); }

} /* namespace GuiRefreshDialogCImage */

#endif

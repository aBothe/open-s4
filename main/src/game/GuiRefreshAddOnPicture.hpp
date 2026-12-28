/* game/GuiRefreshAddOnPicture.hpp - 0x532740: the add-on campaign's picture refresh. It sets the picture of dialog 8 and its text, then
   plays the speech file of the picture (Snd\Campaign\ao_picture<n>...). When the file is not found it shows the text 0x184 in the
   error dialog (dialog 0x14). A free function; the owner is not known (its caller 0x532B1A is in the campaign's dispatcher). */
#ifndef S4R_GUIREFRESHADDONPICTURE_HPP
#define S4R_GUIREFRESHADDONPICTURE_HPP

#include "msvc6.h"

/* 0x532740 (cdecl, no arguments; plain ret; the eax left behind is not read: the caller 0x532B1A sets al itself) */
void CC_CDECL S4R_RefreshAddOnPicture(void); /* GuiRefreshAddOnPicture.cpp */

namespace GuiRefreshAddOnPicture {

/* 0x007B43CC */
inline int32_t &PictureIndex() { return GAME_VAR(int32_t, EXE_ADDRESS(0x007B43CC)); }

} /* namespace GuiRefreshAddOnPicture */

#endif

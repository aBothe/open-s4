/* game/GuiRefreshDialog29Goods.hpp - GUI refresh of dialog 0x29 (the goods and garrison panel of the cart state at 0x794294). A free
   function: the owner is not known, see GuiRefreshDialog29Goods.cpp. */
#ifndef S4R_GUIREFRESHDIALOG29GOODS_HPP
#define S4R_GUIREFRESHDIALOG29GOODS_HPP

#include "msvc6.h"

/* 0x52E850 (cdecl, no arguments; ret 0): nothing when the GUI engine does not exist (0xA32A0C). Otherwise the mode word at 0x794294
   chooses the controls of dialog 0x29: 0x16 and 0x18 hide and set the first controls, 0x15 and the others use the flags 0x79438B,
   0x79438A and 0x794388. Then fifteen entries (12 bytes from 0x794298: kind, current, max) are shown with their images, texts and
   tooltips, and the counter 0x79438C (with the limit 0x794390 when 0x794389 is set) is written to control 0x6C5. */
void CC_CDECL S4R_RefreshDialog29Goods(void);

#endif

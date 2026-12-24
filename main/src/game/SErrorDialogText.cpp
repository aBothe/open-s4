/* game/SErrorDialogText.cpp - the error text of the error dialog (see SErrorDialogText.hpp). Only the release of the global text at
   0xA15890 is here; the menus assign it (MSVCP60_Assign). The MSVCP60 _Tidy import frees the buffer as the original's inline code does. */
#include "s4.h"
#include "game/SErrorDialogText.hpp"
#include "msvc6_string.h"

/* 0x53EEB0 (see the header) */
void CC_CDECL S4R_SErrorDialogText_Release(void)
{
    MSVCP60_Tidy(game::SErrorDialogText::Text(), true);
}

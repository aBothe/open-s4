/* game/SErrorDialogText.cpp - the error text of the error dialog (see SErrorDialogText.hpp). Only the release of the global text at
   0xA15890 is here; the menus assign it (MSVCP60_Assign). The MSVCP60 _Tidy import frees the buffer as the original's inline code does. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/SErrorDialogText.hpp"
#include "msvc6_string.h"

/* 0x53EEB0 (see the header) */
void CC_CDECL S4R_SErrorDialogText_Release(void)
{
    MSVCP60_Tidy(game::SErrorDialogText::Text(), true);
}

/* 0x53EDC0 (cdecl, no arguments; ret 0): the dynamic initializer of the error text from the empty literal at 0x6829C4. The
 * listing stores the top byte of the saved ecx as the allocator byte; it is written as the empty allocator (0). */
void CC_CDECL S4R_SErrorDialogText_Init(void)
{
    msvc6::InitMsvcStringFromLiteral(*game::SErrorDialogText::Text(), reinterpret_cast<const char *>(EXE_ADDRESS(0x006829C4)));
    S4R_NO_TAIL_JUMP();
}

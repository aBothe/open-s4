/* game/SErrorDialogText.hpp - the text the error dialog (0x14) shows, set by the menu states before they open it */
#ifndef S4R_SERRORDIALOGTEXT_HPP
#define S4R_SERRORDIALOGTEXT_HPP

#include "msvc6.h"

namespace game {
struct SErrorDialogText {
    /* 0xA15890: std::string shown by the error dialog (0x14) */
    static msvc6::MsvcString *Text() { return reinterpret_cast<msvc6::MsvcString *>(EXE_ADDRESS(0x00A15890)); }
};
}

/* 0x53EEB0 (cdecl, no arguments; ret 0): the destructor of the error text (SErrorDialogText::Text()): the buffer is released through
   MSVCP60 _Tidy(true), so the pointer, length and capacity are cleared (SErrorDialogText.cpp). */
void CC_CDECL S4R_SErrorDialogText_Release(void);

/* 0x53EDC0 (cdecl, no arguments; ret 0): the dynamic initializer of the error text: an empty std::string (the literal at
   0x6829C4 is ""), registered for its destructor 0x53EEB0 (SErrorDialogText.cpp). */
void CC_CDECL S4R_SErrorDialogText_Init(void);

#endif

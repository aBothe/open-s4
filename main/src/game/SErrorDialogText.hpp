/* game/SErrorDialogText.hpp - the text the error dialog (0x14) shows, set by the menu states before they open it */
#ifndef S4R_SERRORDIALOGTEXT_HPP
#define S4R_SERRORDIALOGTEXT_HPP

#include "msvc6.h"

namespace game {
struct SErrorDialogText {
    /* 0xA15890: std::string shown by the error dialog (0x14) */
    static msvc6::MsvcString *Text() { return reinterpret_cast<msvc6::MsvcString *>(0x00A15890); }
};
}

#endif

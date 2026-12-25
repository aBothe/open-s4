/* game/GuiRefreshCameraWindow.hpp - the camera window setup of the GUI (the followed object and the camera triangle size). A free function. */
#ifndef S4R_GUIREFRESHCAMERAWINDOW_HPP
#define S4R_GUIREFRESHCAMERAWINDOW_HPP

#include "msvc6.h"

/* 0x55F2E0 (cdecl, no arguments; ret 0): nothing when the text manager does not exist (0xA32A3C). Otherwise the followed object id (word
   0xA18262) and its serial (dwords 0xA18264 and 0xA18268) are cleared, the camera window of the GfxEngine (0xA32A08) is enabled with
   (true, 0x10, 0x332, 0xAE, 0xBE), the global 0x66177C is set to 0x18 and the camera triangle size is set to 0x18 << 16. */
void CC_CDECL S4R_SetupCameraWindow(void);

#endif

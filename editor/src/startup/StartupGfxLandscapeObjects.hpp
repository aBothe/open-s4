/* StartupGfxLandscapeObjects.hpp - the landscape object step of the editor's GfxManager (S4Editor.exe, 0x404730): the hook
 * entry point of StartupGfxLandscapeObjects.cpp. */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace startup {

/* 0x404730 (thiscall, no stack arguments; ret; returns al = 1, the callers do not read it). Puts the animated water index
 * ranges (SetIndexWave1 to SetIndexWave16), the boundary stones (SetIndexBorderstone) and the landscape objects from index
 * 0x1000 (PutLandscapeObject) into IGfxEngine. Same instructions as CGfxManager::PutLandscapeObjects of S4_Main.exe (0x587400),
 * which is the guide for the names. */
bool CC_THISCALL S4R_GfxManager_PutLandscapeObjects(void *self);

} // namespace startup
} // namespace editor

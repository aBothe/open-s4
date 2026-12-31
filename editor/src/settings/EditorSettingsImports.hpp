/* EditorSettingsImports.hpp - the globals of S4Editor.exe that EditorSettings.cpp and CursorPreview.cpp read: the GfxEngine
 * object and two flags. The functions are not here: GfxEngine.dll's exports are bound in imports/GfxEngineImports.hpp, and the
 * registry functions are the system DLL's, called directly. */
#pragma once

#include <stdint.h>

#include "Original.hpp"

namespace editor {
namespace settings {
namespace imports {

inline void *&GfxEngine() { return OriginalGlobal<void *>(0x46CE60); }
/* byte flags: the original tests them with test al, al, so they stay bytes */
inline uint8_t &GfxInhibited() { return OriginalGlobal<uint8_t>(0x46CE5E); }
inline uint8_t &RenderAndShowFrame() { return OriginalGlobal<uint8_t>(0x48DB14); }

} // namespace imports
} // namespace settings
} // namespace editor

/* EditorSettingsImports.hpp - the imports and globals of S4Editor.exe that EditorSettings.cpp uses. The functions are read from the
 * editor's import address table at each call (the slot address is the original's), so the same DLL entry is called as before.
 * GfxEngine.dll exports are stdcall members: the engine object is the first stack argument. advapi32 is not in the DLL's link line,
 * so its functions are called through the editor's slots too. */
#ifndef S4E_SETTINGS_EDITORSETTINGSIMPORTS_HPP
#define S4E_SETTINGS_EDITORSETTINGSIMPORTS_HPP

#include <stdint.h>

#include "Original.hpp"
#include "msvc6.h"

namespace editor {
namespace settings {
namespace imports {

/* GfxEngine.dll, IGfxEngine (the engine object is the global at 0x46CE60) */
using SetVisibilityFunction = bool(CC_STDCALL *)(void *engine, int32_t surfaceId, bool visible);
using SolidColorFillFunction = bool(CC_STDCALL *)(void *engine, int32_t surfaceId, uint8_t red, uint8_t green, uint8_t blue);
using BeginWriteFunction = uint16_t *(CC_STDCALL *)(void *engine, int32_t surfaceId, uint32_t *pitch);
using EndWriteFunction = bool(CC_STDCALL *)(void *engine, int32_t surfaceId);
using SetPositionFunction = bool(CC_STDCALL *)(void *engine, int32_t surfaceId, int32_t x, int32_t y);
using OutputSizeFunction = int32_t(CC_STDCALL *)(void *engine);
using RenderFrameFunction = bool(CC_STDCALL *)(void *engine, bool first, bool second);
using ShowFrameFunction = bool(CC_STDCALL *)(void *engine);

/* advapi32.dll */
using RegOpenKeyFunction = int32_t(CC_STDCALL *)(void *root, const char *subKey, void **result);
using RegQueryValueFunction = int32_t(CC_STDCALL *)(void *key, const char *valueName, void *reserved, void *type, void *data, void *dataSize);
using RegCloseKeyFunction = int32_t(CC_STDCALL *)(void *key);

/* CRT free of the editor's MSVCRT heap, called with one argument (cdecl) */
using FreeFunction = void(CC_CDECL *)(void *block);

inline void *&GfxEngine() { return OriginalGlobal<void *>(0x46CE60); }
/* byte flags: the original tests them with test al, al, so they stay bytes */
inline uint8_t &GfxInhibited() { return OriginalGlobal<uint8_t>(0x46CE5E); }
inline uint8_t &RenderAndShowFrame() { return OriginalGlobal<uint8_t>(0x48DB14); }

inline SetVisibilityFunction &SetVisibilityOfGuiSurface() { return OriginalGlobal<SetVisibilityFunction>(0x4450E4); }
inline SolidColorFillFunction &SolidColorFillGuiSurface() { return OriginalGlobal<SolidColorFillFunction>(0x445090); }
inline BeginWriteFunction &BeginWriteToSurface() { return OriginalGlobal<BeginWriteFunction>(0x445098); }
inline EndWriteFunction &EndWriteToSurface() { return OriginalGlobal<EndWriteFunction>(0x44509C); }
inline SetPositionFunction &SetGuiSurfacePosition() { return OriginalGlobal<SetPositionFunction>(0x445094); }
inline OutputSizeFunction &GetOutputHeight() { return OriginalGlobal<OutputSizeFunction>(0x4450F4); }
inline OutputSizeFunction &GetOutputWidth() { return OriginalGlobal<OutputSizeFunction>(0x4450F8); }
inline RenderFrameFunction &RenderFrame() { return OriginalGlobal<RenderFrameFunction>(0x4450B4); }
inline ShowFrameFunction &ShowFrame() { return OriginalGlobal<ShowFrameFunction>(0x4450BC); }

inline RegCloseKeyFunction &RegCloseKey() { return OriginalGlobal<RegCloseKeyFunction>(0x445000); }
inline RegOpenKeyFunction &RegOpenKeyA() { return OriginalGlobal<RegOpenKeyFunction>(0x445004); }
inline RegQueryValueFunction &RegQueryValueExA() { return OriginalGlobal<RegQueryValueFunction>(0x445008); }

/* a code address, not an import slot: the function itself */
inline FreeFunction CrtFree() { return Original<FreeFunction>(0x44452E); }

} // namespace imports
} // namespace settings
} // namespace editor

#endif

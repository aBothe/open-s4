/* EditorApplicationGfxEngine.hpp - the GfxEngine.dll exports the application functions call. The editor calls them through
 * import slots of S4Editor.exe (`call dword ptr [slot]`); the slot holds the export's address once the loader has filled it. */
#ifndef S4E_APPLICATION_GFX_ENGINE_HPP
#define S4E_APPLICATION_GFX_ENGINE_HPP

#include <stdint.h>

#include "Original.hpp"

namespace editor::application {

/* the export is read from its slot at each call, as the original does */
template <class Function> Function GfxEngineImport(uintptr_t importSlot)
{
    return reinterpret_cast<Function>(OriginalGlobal<uintptr_t>(importSlot));
}

/* IGfxEngine::GetOutputWidth / GetOutputHeight (0x4450F8, 0x4450F4): int, stdcall, this */
using GfxEngineGetOutputSize = int32_t(__stdcall *)(void *engine);
constexpr uintptr_t kGfxEngineGetOutputWidthSlot = 0x4450F8;
constexpr uintptr_t kGfxEngineGetOutputHeightSlot = 0x4450F4;

/* IGfxEngine::SetScrollOffsets (0x4450F0): void, stdcall, this, x, y */
using GfxEngineSetScrollOffsets = void(__stdcall *)(void *engine, int32_t x, int32_t y);
constexpr uintptr_t kGfxEngineSetScrollOffsetsSlot = 0x4450F0;

/* IGfxEngine::GetScreenOffsetsByMapIndices (0x445084): static, int, stdcall, four arguments (no this) */
/* the two int32_t * arguments are written: the third receives the result for the second input, the fourth the one for the first */
using GfxEngineGetScreenOffsetsByMapIndices = int32_t(__stdcall *)(int32_t, int32_t, int32_t *, int32_t *);
constexpr uintptr_t kGfxEngineGetScreenOffsetsByMapIndicesSlot = 0x445084;

} // namespace editor::application

#endif

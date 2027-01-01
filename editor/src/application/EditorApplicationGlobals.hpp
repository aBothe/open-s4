/* EditorApplicationGlobals.hpp - globals of S4Editor.exe that the application functions (0x405000 - 0x406FFF) read or
 * write. They stay in the exe's memory while the original code still uses them (see Original.hpp). */
#pragma once

#include <stdint.h>

#include "Original.hpp"
#include "gfx/GfxRenderGlobals.hpp"

namespace editor::application {

/* 0x46CE60: IGfxEngine interface pointer, passed as `this` to the GfxEngine.dll exports */
inline void *&GfxEngineInterface() { return OriginalGlobal<void *>(0x46CE60); }

/* 0x46CD88 and 0x46CD8C: scroll offsets of the map view (set by CenterViewOnMapIndices) */
inline int32_t &ScrollOffsetX() { return OriginalGlobal<int32_t>(0x46CD88); }
inline int32_t &ScrollOffsetY() { return OriginalGlobal<int32_t>(0x46CD8C); }

/* results of the scaled constants (StoreScaledValueFirst / Second), stored at 0x46378C and 0x46ACA4 of the exe. Nothing
 * reads them: no function of the exe's listing loads either address, so they are kept here. Meaning unknown. */
inline int32_t &ScaledValueFirst() {
    static int32_t value = 0;
    return value;
}
inline int32_t &ScaledValueSecond() {
    static int32_t value = 0;
    return value;
}

/* 0x456F04: one letter of the edition, stored as a dword (SetEditionLetter) */
inline int32_t &EditionLetter() { return ::editor::gfx::RenderConfiguration().editionLetter; }

/* 0x46CE74: the last edition number set (SetEditionLetter); guess: the edition mode */
inline int32_t &EditionMode() { return OriginalGlobal<int32_t>(0x46CE74); }

/* 0x46B014: the 0x800-byte buffer that LoadStringA fills (through 0x408660) */
inline char *LoadedStringBuffer() { return &OriginalGlobal<char>(0x46B014); }

/* a string global at a fixed address, e.g. 0x463790 */
inline char *StringGlobal(uintptr_t address) { return &OriginalGlobal<char>(address); }

/* constants of the scale helpers: the exe's bytes at 0x44559C, 0x4455A0 and 0x4455A4 (1.65f, 256.0f, 1.65f) */
inline float ScaleFactorConstant() { return 1.65f; }
inline float ScaleMultiplierConstant() { return 256.0f; }
inline float ScaleFactorSecondConstant() { return 1.65f; }

/* window class names of the editor, 0x46AC84 and 0x463B20 */
inline const char *FirstWindowClassName() { return &OriginalGlobal<const char>(0x46AC84); }
constexpr int kSecondWindowClassBufferBytes = 40;
/* 0x463B20: the class name of the second window (40 bytes; copied by the entry and read by the window classes) */
inline char *SecondWindowClassBuffer() {
    static char name[kSecondWindowClassBufferBytes] = {};
    return name;
}
inline const char *SecondWindowClassName() { return SecondWindowClassBuffer(); }

} // namespace editor::application

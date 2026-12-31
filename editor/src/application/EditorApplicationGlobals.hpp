/* EditorApplicationGlobals.hpp - globals of S4Editor.exe that the application functions (0x405000 - 0x406FFF) read or
 * write. They stay in the exe's memory while the original code still uses them (see Original.hpp). */
#ifndef S4E_APPLICATION_GLOBALS_HPP
#define S4E_APPLICATION_GLOBALS_HPP

#include <stdint.h>

#include "Original.hpp"

namespace editor::application {

/* 0x46CE60: IGfxEngine interface pointer, passed as `this` to the GfxEngine.dll exports */
inline void *&GfxEngineInterface() { return OriginalGlobal<void *>(0x46CE60); }

/* 0x46CD88 and 0x46CD8C: scroll offsets of the map view (set by CenterViewOnMapIndices) */
inline int32_t &ScrollOffsetX() { return OriginalGlobal<int32_t>(0x46CD88); }
inline int32_t &ScrollOffsetY() { return OriginalGlobal<int32_t>(0x46CD8C); }

/* 0x46378C and 0x46ACA4: results of the scaled constants (StoreScaledValueFirst / Second); meaning unknown */
inline int32_t &ScaledValueFirst() { return OriginalGlobal<int32_t>(0x46378C); }
inline int32_t &ScaledValueSecond() { return OriginalGlobal<int32_t>(0x46ACA4); }

/* 0x456F04: one letter of the edition, stored as a dword (SetEditionLetter) */
inline int32_t &EditionLetter() { return OriginalGlobal<int32_t>(0x456F04); }

/* 0x46CE74: the last edition number set (SetEditionLetter); guess: the edition mode */
inline int32_t &EditionMode() { return OriginalGlobal<int32_t>(0x46CE74); }

/* 0x46B014: the 0x800-byte buffer that LoadStringA fills (through 0x408660) */
inline char *LoadedStringBuffer() { return &OriginalGlobal<char>(0x46B014); }

/* a string global at a fixed address, e.g. 0x463790 */
inline char *StringGlobal(uintptr_t address) { return &OriginalGlobal<char>(address); }

/* 0x44559C, 0x4455A0, 0x4455A4: constants of the scale helpers (1.65, 256.0, 1.65) in the exe's data */
inline float ScaleFactorConstant() { return OriginalGlobal<float>(0x44559C); }
inline float ScaleMultiplierConstant() { return OriginalGlobal<float>(0x4455A0); }
inline float ScaleFactorSecondConstant() { return OriginalGlobal<float>(0x4455A4); }

/* window class names of the editor, 0x46AC84 and 0x463B20 */
inline const char *FirstWindowClassName() { return &OriginalGlobal<const char>(0x46AC84); }
inline const char *SecondWindowClassName() { return &OriginalGlobal<const char>(0x463B20); }

} // namespace editor::application

#endif

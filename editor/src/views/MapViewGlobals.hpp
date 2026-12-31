/* MapViewGlobals.hpp - globals of S4Editor.exe used by the map view code in this folder (still the original's variables).
 * The names are guesses from their use. */
#ifndef S4E_VIEWS_MAPVIEWGLOBALS_HPP
#define S4E_VIEWS_MAPVIEWGLOBALS_HPP

#include <stdint.h>

#include "Original.hpp"

namespace editor {
namespace views {

/* 0x4571A0: width and height of the square map */
inline int32_t &ViewMapSize() { return OriginalGlobal<int32_t>(0x4571A0); }
/* 0x48DB18: the ground cells, 4 bytes each (byte 1: the value the fill function replaces; byte 3 bit 7: border) */
inline uint8_t *ViewGroundCells() { return OriginalGlobal<uint8_t *>(0x48DB18); }
/* 0x48DB1C: 4 bytes per cell, byte 3: high nibble a kind, low nibble a variant (guess) */
inline uint8_t *ViewMarkCells() { return OriginalGlobal<uint8_t *>(0x48DB1C); }
/* 0x48DB24 and 0x48DB28: one word per cell, the two graphics drawn for a mark */
inline uint16_t *ViewMarkGraphics() { return OriginalGlobal<uint16_t *>(0x48DB24); }
inline uint16_t *ViewMarkVariantGraphics() { return OriginalGlobal<uint16_t *>(0x48DB28); }
/* 0x46C8D8: non-zero while the marks are shown (guess) */
inline int32_t &ViewMarksShown() { return OriginalGlobal<int32_t>(0x46C8D8); }
/* 0x46CE60: the IGfxEngine interface pointer */
inline void *&ViewGfxEngine() { return OriginalGlobal<void *>(0x46CE60); }

} // namespace views
} // namespace editor

#endif

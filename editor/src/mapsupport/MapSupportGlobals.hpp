/* MapSupportGlobals.hpp - the editor's globals that the map support functions read (0x48DB24, 0x4571A0). They stay in
 * S4Editor.exe's memory while original code uses them too (Original.hpp). */
#pragma once

#include <stdint.h>

#include "Original.hpp"

namespace editor {
namespace mapsupport {

/* 0x48DB24: one word per map cell of the minimap (cleared and stamped by RandomMapSetup::StampSlotsIntoMinimap) */
inline uint16_t *&MinimapWords() { return OriginalGlobal<uint16_t *>(0x48DB24); }

/* 0x4571A0: the width of the map in cells (the map is square) */
inline int32_t &MapWidth() {
    static int32_t width = 0x100;
    return width;
}

} // namespace mapsupport
} // namespace editor

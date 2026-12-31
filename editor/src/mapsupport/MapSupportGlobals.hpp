/* MapSupportGlobals.hpp - the editor's globals that the map support functions read (0x48DB24, 0x4571A0). They stay in
 * S4Editor.exe's memory while original code uses them too (Original.hpp). */
#ifndef S4E_MAPSUPPORT_MAPSUPPORTGLOBALS_HPP
#define S4E_MAPSUPPORT_MAPSUPPORTGLOBALS_HPP

#include <stdint.h>

#include "Original.hpp"

namespace editor {
namespace mapsupport {

/* 0x48DB24: one word per map cell of the minimap (cleared and stamped by RandomMapSetup::StampSlotsIntoMinimap) */
inline uint16_t *&MinimapWords() { return OriginalGlobal<uint16_t *>(0x48DB24); }

/* 0x4571A0: the width of the map in cells (the map is square) */
inline int32_t &MapWidth() { return OriginalGlobal<int32_t>(0x4571A0); }

} // namespace mapsupport
} // namespace editor

#endif

/* MapCheckVictory.hpp - the checks of 0x420480 on the victory conditions of the map (parties, buildings, time and areas), from
 * 0x4212A5 to 0x4217AB of the listing. They run only when the map's mode bit ModeMapTypeB is set. */
#pragma once

#include "mapcheck/MapCheckState.hpp"

namespace editor {
namespace mapcheck {

/* 0x42129E to 0x4217AB: the victory record at 0x485258 (VictoryConditionRecord). Each enabled part is checked against the
 * start cells of the players (CellFirstByte): parties (0x1AC), buildings (0x1AD), time (0x1AF), areas (0x1C3 outside the
 * map, 0x1AE when an area's kind cell matches the cell of player 0). Each part reports at most one problem. */
void CheckVictoryConditionParts(MapCheckState &state);

} // namespace mapcheck
} // namespace editor

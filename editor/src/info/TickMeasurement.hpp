/* TickMeasurement.hpp - starts a measurement with GetTickCount (guess from 0x4267F0: the two globals are a start stamp and a
 * counter that is reset). */
#pragma once

namespace editor {
namespace info {

/* 0x4267F0 (cdecl, no arguments; ret): stores GetTickCount() in the global at 0x48ED50 and 0 in 0x48ED54. */
void StartTickMeasurement();

} // namespace info
} // namespace editor

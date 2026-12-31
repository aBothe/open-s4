/* MovedGlobalsLog.hpp - writes the new address of each global that was moved out of S4Editor.exe into the rebuild's
 * sources, so that the test scripts (which poke the original addresses) can find them in the log. Called by
 * MovedData::Switch, when the addresses are the ones of the copy. */
#pragma once

namespace editor::data {

/* writes one line per moved global to the log: "global <original address hex> at <new address hex>" */
void LogMovedGlobals();

} // namespace editor::data

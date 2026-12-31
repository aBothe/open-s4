/* MapCheck.hpp - the map check of the editor (0x420480): it appends the report of the map's problems to the string that the caller
 * gives. MapCheck.cpp holds the entry part and the order of the blocks; the blocks are in MapCheckRecordCounts.cpp,
 * MapCheckStartChecks.cpp, MapCheckSlotCells.cpp, MapCheckVictory.cpp, MapCheckStartDistance.cpp, MapCheckLateChecks.cpp and
 * MapCheckSummary.cpp. The callers (world/MapSaveFlow.cpp, mainwindow/ViewAndFileCommands_Map.cpp) call S4R_CheckMap. */
#pragma once

#include <stdint.h>

#include "msvc6.h"
#include "msvc6_string.h"

namespace editor {
namespace mapcheck {

/* 0x420480 (cdecl, two arguments: the report (a std::string, the text is appended to it) and the mode (0 lists the section headers
 * too, other values only count); ret; returns eax: the number of problem blocks of the first sections (the problem count of
 * MapCheckState::ProblemCount), or -1 when a region grid cannot be allocated or initialised). */
int32_t CC_CDECL S4R_CheckMap(msvc6::MsvcString *report, int32_t mode);

} // namespace mapcheck
} // namespace editor

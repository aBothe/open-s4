/* MovedGlobalsLog.cpp - the log lines of the globals moved into the sources (see MovedGlobalsLog.hpp). */
#include "data/MovedGlobalsLog.hpp"

#include <stdint.h>

#include "mainwindow/ObjectRecordTable.hpp"
#include "mapsupport/MapSupportGlobals.hpp"

/* the logger of EditorDllMain.cpp (writes to S4EditorRebuild.log next to the DLL) */
void S4R_Log(const char *format, ...);

namespace editor::data {

void LogMovedGlobals() {
    /* 0x44F0C0: the object records (ObjectRecordTable) */
    S4R_Log("global 0x%x at 0x%x", 0x44F0C0u,
            static_cast<unsigned>(reinterpret_cast<uintptr_t>(mainwindow::ObjectRecordTable::Entries())));
    /* 0x4571A0: the width of the map (MapWidth) */
    S4R_Log("global 0x%x at 0x%x", 0x4571A0u,
            static_cast<unsigned>(reinterpret_cast<uintptr_t>(&mapsupport::MapWidth())));
}

} // namespace editor::data

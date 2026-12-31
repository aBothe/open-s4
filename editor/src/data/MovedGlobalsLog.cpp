/* MovedGlobalsLog.cpp - the log lines of the globals moved into the sources (see MovedGlobalsLog.hpp). Called by
 * MovedData::Switch, after the switch, so the lines give the addresses that the rebuilt code uses. */
#include "data/MovedGlobalsLog.hpp"

#include <stdint.h>

#include "Original.hpp"
#include "mainwindow/ObjectRecordTable.hpp"
#include "mapsupport/MapSupportGlobals.hpp"

/* the logger of EditorDllMain.cpp (writes to S4EditorRebuild.log next to the DLL) */
void S4R_Log(const char *format, ...);

namespace editor::data {

namespace {

/* a global of the exe that the test scripts poke by its original address */
void LogGlobal(uintptr_t originalAddress)
{
    S4R_Log("global 0x%x at 0x%x", static_cast<unsigned>(originalAddress), static_cast<unsigned>(OriginalAddress(originalAddress)));
}

} // namespace

void LogMovedGlobals() {
    /* 0x44F0C0: the object records (ObjectRecordTable) */
    S4R_Log("global 0x%x at 0x%x", 0x44F0C0u,
            static_cast<unsigned>(reinterpret_cast<uintptr_t>(mainwindow::ObjectRecordTable::Entries())));
    /* 0x4571A0: the width of the map (MapWidth) */
    S4R_Log("global 0x%x at 0x%x", 0x4571A0u,
            static_cast<unsigned>(reinterpret_cast<uintptr_t>(&mapsupport::MapWidth())));
    LogGlobal(0x46CB2C);
    LogGlobal(0x46CB2E);
    LogGlobal(0x46CB2F);
    LogGlobal(0x46C8B8);
    LogGlobal(0x48ED50);
    LogGlobal(0x48DB18);
}

} // namespace editor::data

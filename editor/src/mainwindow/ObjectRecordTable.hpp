/* ObjectRecordTable.hpp - the table of 541 object records of S4Editor.exe at 0x44F0C0 (56 bytes each) and
 * one added record. The table is owned
 * here; its starting values are copied in ObjectRecordTable.cpp from the exe. Indexes are not checked, as in the original. */
#pragma once

#include <stdint.h>

#include "mainwindow/ObjectRecordTableEntry.hpp"

namespace editor::mainwindow {

class ObjectRecordTable final {
public:
    static constexpr uint32_t kOriginalEntryCount = 541;
    /* appended to the original's records, which have no tool for the storage area; the existing indices stay */
    static constexpr uint32_t kStorageAreaIndex = kOriginalEntryCount;
    static constexpr uint32_t kEntryCount = kOriginalEntryCount + 1;

    static ObjectRecordTableEntry *Entries();
    static ObjectRecordTableEntry &At(uint32_t index);

private:
    static ObjectRecordTableEntry s_entries[kEntryCount];
};

} // namespace editor::mainwindow

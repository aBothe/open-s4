/* ObjectRecordTableEntry.hpp - one of the 541 records of 56 bytes of S4Editor.exe at 0x44F0C0 (also read by
 * world\WorldRecords, from 0x44F0C6). Only the fields that the ported functions use are named. */
#ifndef S4E_MAINWINDOW_OBJECTRECORDTABLEENTRY_HPP
#define S4E_MAINWINDOW_OBJECTRECORDTABLEENTRY_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor::mainwindow {

struct ObjectRecordTableEntry {
    uint16_t group;        /* 0x00: group of the tool tree; a larger one in the next record makes this a parent */
    uint16_t nameStringId; /* 0x02: string of the language DLL */
    uint8_t isFolder;      /* 0x04: not selectable as a tool (guess) */
    uint8_t unknown0x05;
    uint16_t category;     /* 0x06: the tool's code (0x1F5 for the objects of the landscape brushes) */
    uint8_t unknown0x08[2];
    uint8_t resetsToolWidth; /* 0x0A: selecting it presses button 0x3EC of the window at 0x46CDB8 (guess) */
    char name[45];         /* 0x0B: loaded from nameStringId when empty (0x406DA0) */
};

static_assert(offsetof(ObjectRecordTableEntry, category) == 6, "ObjectRecordTableEntry::category");
static_assert(offsetof(ObjectRecordTableEntry, name) == 0x0B, "ObjectRecordTableEntry::name");
static_assert(sizeof(ObjectRecordTableEntry) == 56, "ObjectRecordTableEntry size");

} // namespace editor::mainwindow

#endif

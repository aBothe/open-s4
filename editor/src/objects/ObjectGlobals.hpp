/* ObjectGlobals.hpp - the editor's globals of the object code that the ported functions read or write. They stay in
 * S4Editor.exe's memory while original code uses them too (Original.hpp). The map width is mapsupport::MapWidth(). */
#pragma once

#include <stdint.h>

#include "Original.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "info/PointPairCursor.hpp"
#include "objects/ObjectEntryLog.hpp"
#include "imports/GfxEngineImports.hpp"

namespace editor {
namespace objects {

/* 0x48DB28: one word per map cell (index y * MapWidth + x), written by ObjectRecordList::StampRecordCells. The owner
 * is a guess: a grid next to the minimap words of 0x48DB24. */
inline uint16_t *&RecordStampWords() { return OriginalGlobal<uint16_t *>(0x48DB28); }

/* 0x48DB1C: four bytes per map cell: byte 1 (guess: the owner), byte 2 (flags) */
inline uint8_t *CellInfoGrid() { return OriginalGlobal<uint8_t *>(0x48DB1C); }

/* 0x48DB18: four bytes per map cell: byte 1 (guess: the ground type), byte 3 (bit 7: border) */
inline uint8_t *GroundGrid() { return OriginalGlobal<uint8_t *>(0x48DB18); }

/* 0x46CEE8: the PointPairCursor of the spread offsets (guess: a random spread around a point) */
inline info::PointPairCursor *SpreadOffsetCursor() { return reinterpret_cast<info::PointPairCursor *>(OriginalAddress(uintptr_t(0x46CEE8))); }

/* 0x417110 on the recorder at 0x48DB0C (thiscall, key, tag, old value): one undo step */
inline void RecordChange(uint32_t key, uint32_t tag, uint32_t value) {
    S4R_ObjectEntryLog_Append(static_cast<ObjectEntryLog *>(OriginalGlobal<void *>(0x48DB0C)), key, tag, value);
}

/* tells the engine that a cell and its six neighbours changed (GfxEngine's UpdateWorldPosition, stdcall, the engine of
 * 0x46CE60 first), skipping neighbours near the first and last row as 0x416660 and 0x4169E0 do */
inline void UpdateWorldAround(int32_t cell) {
    auto update = ::editor::imports::gfxengine::UpdateWorldPosition();
    void *&engine = OriginalGlobal<void *>(0x46CE60);
    int32_t &width = ::editor::mapsupport::MapWidth();
    update(engine, cell);
    if (cell >= width + 1) {
        update(engine, cell - 1);
        update(engine, cell - width - 1);
        update(engine, cell - width);
    }
    if (cell < (width - 1) * width - 1) {
        update(engine, cell + 1);
        update(engine, width + cell + 1);
        update(engine, width + cell);
    }
}

} // namespace objects
} // namespace editor

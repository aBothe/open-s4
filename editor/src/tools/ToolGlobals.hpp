/* ToolGlobals.hpp - the editor globals that the tool functions read and write. They stay in S4Editor.exe's memory while
 * original code uses them too (Original.hpp). The names are guesses from the code that uses them, except MapWidth, which
 * is the same global as mapsupport::MapWidth. */
#ifndef EDITOR_TOOLS_TOOLGLOBALS_HPP
#define EDITOR_TOOLS_TOOLGLOBALS_HPP

#include <stdint.h>

#include "Original.hpp"

namespace editor {
namespace tools {

/* 0x4571A0: the width of the map in cells (the map is square) */
inline int32_t &MapWidthGlobal() { return OriginalGlobal<int32_t>(0x4571A0); }

/* 0x4879E4: MapWidth squared, stored by ToolStoreMapCellCount (0x4114E0) */
inline uint32_t &MapCellCountGlobal() { return OriginalGlobal<uint32_t>(0x4879E4); }

/* 0x48DB28: one word per map cell (guess: the cell word) */
inline uint16_t *&CellWordsGlobal() { return OriginalGlobal<uint16_t *>(0x48DB28); }

/* 0x48DB20: one byte of flags per map cell (guess) */
inline uint8_t *&CellFlagsGlobal() { return OriginalGlobal<uint8_t *>(0x48DB20); }

/* 0x48DB1C: four bytes per map cell: byte 0 (guess: the cell is in use when nonzero), byte 1 (a cell kind), byte 2 (flags) */
inline uint8_t *&CellInfoGlobal() { return OriginalGlobal<uint8_t *>(0x48DB1C); }

/* 0x48DB24: the minimap words (mapsupport::MinimapWords); the functions clear its first dword */
inline void *&MinimapWordsGlobal() { return OriginalGlobal<void *>(0x48DB24); }

/* 0x48DB0C: the undo recorder that 0x417110 writes to (guess) */
inline void *&UndoRecorderGlobal() { return OriginalGlobal<void *>(0x48DB0C); }

/* 0x48DAF4: the entry list that ToolTryAddEntry adds to (guess) */
inline void *&EntryListGlobal() { return OriginalGlobal<void *>(0x48DAF4); }

/* 0x485580: the object of the random map setup (its slots are written by 0x424C20 and 0x424C40; guess) */
inline void *RandomMapSetupObject() { return reinterpret_cast<void *>(uintptr_t(0x485580)); }

/* 0x485238, 0x48523C, 0x485240: three int32 values, returned as a group by ToolTripleForCellWord */
inline int32_t &TripleFirstGlobal() { return OriginalGlobal<int32_t>(0x485238); }
inline int32_t &TripleSecondGlobal() { return OriginalGlobal<int32_t>(0x48523C); }
inline int32_t &TripleThirdGlobal() { return OriginalGlobal<int32_t>(0x485240); }

/* 0x46CB31 to 0x46CB34: one flag byte per cell kind (guess: kind 0 at 0x46CB33, kind 1 at 0x46CB34, kind 2 at 0x46CB32,
 * kind 3 at 0x46CB31) */
inline uint8_t &KindEnabledFlag0() { return OriginalGlobal<uint8_t>(0x46CB33); }
inline uint8_t &KindEnabledFlag1() { return OriginalGlobal<uint8_t>(0x46CB34); }
inline uint8_t &KindEnabledFlag2() { return OriginalGlobal<uint8_t>(0x46CB32); }
inline uint8_t &KindEnabledFlag3() { return OriginalGlobal<uint8_t>(0x46CB31); }

} // namespace tools
} // namespace editor

#endif

/* game/ai/AIMapCells.hpp - the map cell readers of the AI (cdecl, one cell index argument, the cell index is
   y * stride + x with the stride in 0x7D8948). Their originals are 0x5080F0, 0x508110, 0x508140, 0x508160 and 0x508180.
   The tables: table A (pointer at 0x9A4124, one word per cell) and table B (pointer at 0x9A4128, one word per cell) index
   the tile records (game/map/TileRecord.hpp); the cell flag bytes are at the pointer 0x681CF0 (one byte per cell); the cell records
   (4 bytes per cell) are at the pointer 0x6829A0, the kind byte at +1.
   The names are guesses from what the readers return; the original names are not known. Namespace game::ai. */
#ifndef S4R_AIMAPCELLS_HPP
#define S4R_AIMAPCELLS_HPP

#include "game/movement/WalkTables.hpp"
#include "msvc6.h"
#include "game/map/CellIndex.hpp"
#include "game/map/CFogging.hpp"

namespace game::ai {
/* 0x5080F0: the low word of the record of the cell's table A entry (the cell value the suicide mission compares) */
uint32_t MapCellRecordLow(game::map::CellIndex cell);
/* 0x508140: the high word of the same record */
uint32_t MapCellRecordHigh(game::map::CellIndex cell);
/* 0x508110: table B's word of the cell; a word of 0x8000 or more counts as 0; then the record's low word */
uint32_t MapCellRecordLowFromB(game::map::CellIndex cell);
/* 0x508160: the cell's flag byte, bit 0 */
uint32_t MapCellFlagBit0(game::map::CellIndex cell);
/* 0x5080D0: the owning player of the cell's table-A record */
uint32_t MapCellRecordNibble(game::map::CellIndex cell);
/* 0x508180: 1 when the cell record's kind byte (+1) is 0x20 (the rock kind), else 0 */
uint32_t MapCellIsRock(game::map::CellIndex cell);
/* 0x5080A0 (cdecl, two signed offsets): |a| + |b| when a and b have opposite signs, else the larger of |a| and |b| (the compare is signed) */
int32_t MapCellDistance(int32_t a, int32_t b);
/* 0x508C90 (cdecl, four arguments: the start's x and y (read only), the value and the ring index; ret 0): true when a cell of the
   ring (its offsets from the start, on the map) has a record whose low word is the value. Needs a positive value. */
bool RingFindsRecordLow(uint32_t *x, uint32_t *y, uint32_t value, uint32_t range);
/* 0x51DFE0 (cdecl, three arguments: x, y, ring index; ret 0; al): false when an on-map cell of the ring has flag bit 2 (0x04 in the
   flag byte table); true when none has. The name is a guess from the test. */
bool RingFreeOfFlag4(int32_t x, int32_t y, uint32_t ring);
/* 0x51E070 (cdecl, three arguments: x, y, ring index; ret 0; al): false when an on-map cell of the ring has flag bit 2 clear; true
   when every on-map cell has it set. The name is a guess from the test. */
bool RingAllFlag4(int32_t x, int32_t y, uint32_t ring);
/* 0x51DF30 (cdecl, four arguments: x, y, the ring index and the player; ret 0; al): false when an on-map cell of the ring has an owner other
   than the player and a terrain kind byte above 8; true otherwise. */
bool RingNoForeignOwnerOnHighKind(int32_t x, int32_t y, uint32_t ring, uint32_t player);
/* 0x51DD10 (cdecl, three stack arguments: player, x, y; ret 0; the result is eax: -1, 0 or 1; the name is a guess, the
   meaning is what the callers test: 0 is the cell owned by the player, 1 a player's cell found nearby, the caller
   accepts >= 0). The cell index is y * W + x with W at 0x6829A8. */
int32_t PlayerCellCheck(uint32_t player, uint32_t x, uint32_t y);
/* 0x5093F0 (cdecl, three stack arguments: the x and y pointers and the ring index; plain ret): the free cells of the start's
   sector on the ring. Returns 1 and moves (*x, *y) to such a cell with a neighbour that has flag bit 2; else -1 and moves it
   to the first such cell; 0 (nothing written) when the start is off the map, in no sector, or the ring has no such cell. */
int32_t FindSectorCell(uint32_t *x, uint32_t *y, uint32_t range);

/* the search rings (0x508D50, 0x509370, and the sector code's copies): the offset count of ring r is a word at 0x66E5BE + 4 * r;
   the offsets are signed byte pairs at 0x66E6EC + 4 * i (dx) and +1 (dy) */
inline uint16_t RingOffsetCount(uint32_t range) { return game::map::CFogging::SightRingCount(range); }
inline int8_t RingDx(uint32_t i) { return game::movement::WalkTables::Spiral()[4 * i]; }
inline int8_t RingDy(uint32_t i) { return game::movement::WalkTables::Spiral()[4 * i + 1]; }
/* the six layer offsets (dwords at 0x681E20 + 4 * n, added to the flag map's cell index); the names of the layers are not known */
inline uint32_t LayerOffset(uint32_t n) { return static_cast<uint32_t>(game::movement::WalkTables::NearOffsets()[n]); }
}

/* hook entry points (cdecl; the rebuilt code of AIMapCells.cpp) */
uint32_t CC_CDECL S4R_AIMapCell_RecordLow(uint32_t cell);     /* 0x5080F0 */
uint32_t CC_CDECL S4R_AIMapCell_RecordHigh(uint32_t cell);    /* 0x508140 */
uint32_t CC_CDECL S4R_AIMapCell_RecordLowFromB(uint32_t cell); /* 0x508110 */
uint32_t CC_CDECL S4R_AIMapCell_FlagBit0(uint32_t cell);      /* 0x508160 */
uint32_t CC_CDECL S4R_AIMapCell_RecordNibble(uint32_t cell);  /* 0x5080D0 */
uint32_t CC_CDECL S4R_AIMapCell_IsRock(uint32_t cell);       /* 0x508180 */
int32_t CC_CDECL S4R_AIMapCell_Distance_5080A0(int32_t a, int32_t b); /* 0x5080A0 (cdecl, plain ret) */
int32_t CC_CDECL S4R_AIMapCell_PlayerCellCheck_51DD10(uint32_t player, uint32_t x, uint32_t y); /* 0x51DD10 (cdecl, three arguments, plain ret) */
int32_t CC_CDECL S4R_AIMapCell_CandidateSearch_51D1E0(int32_t x, int32_t y, int32_t radius, uint32_t mask, uint32_t *best); /* 0x51D1E0 (cdecl) */
int32_t CC_CDECL S4R_AIMapCell_Search_51CAE0(int32_t x, int32_t y, int32_t radius, uint32_t kindMask, uint32_t flagMask); /* 0x51CAE0 (cdecl, five arguments) */
uint8_t CC_CDECL S4R_AIMapCell_EnemyInArea_51CDB0(int32_t x, int32_t y, int32_t radius, uint32_t flagArg, int32_t player); /* 0x51CDB0 (cdecl, five arguments, ret 0; the result is al) */
int32_t CC_CDECL S4R_AIMapCell_FindUnflaggedOffset_509370(int32_t *x, int32_t *y); /* 0x509370 (cdecl, two pointer arguments) */
int32_t CC_CDECL S4R_AIMapCell_FindSectorCell_5093F0(uint32_t *x, uint32_t *y, uint32_t range); /* 0x5093F0 (cdecl, plain ret) */
int32_t CC_CDECL S4R_AIMapCell_NearestKind_508D50(int32_t kind, int32_t x0, int32_t y0, uint32_t ring); /* 0x508D50 (cdecl, four arguments, plain ret) */
uint8_t CC_CDECL S4R_AIMapCell_RingFindsRecordLow_508C90(uint32_t *x, uint32_t *y, uint32_t value, uint32_t range); /* 0x508C90 (cdecl, four arguments, ret 0) */
uint8_t CC_CDECL S4R_AIMapCell_RingFreeOfFlag4_51DFE0(int32_t x, int32_t y, uint32_t ring); /* 0x51DFE0 (cdecl, three arguments, ret 0; al) */
uint8_t CC_CDECL S4R_AIMapCell_RingAllFlag4_51E070(int32_t x, int32_t y, uint32_t ring); /* 0x51E070 (cdecl, three arguments, ret 0; al) */
uint8_t CC_CDECL S4R_AIMapCell_NoForeignOwnerOnHighKind_51DF30(int32_t x, int32_t y, uint32_t ring, uint32_t player); /* 0x51DF30 (cdecl, four arguments, ret 0; al) */

int32_t CC_CDECL S4R_AIMapCell_SearchTable807724_51D150(int32_t x, int32_t y, int32_t radius, uint32_t player); /* 0x51D150 (cdecl, four arguments) */
int32_t CC_CDECL S4R_AIMapCell_SearchShiftedBit_51D180(int32_t x, int32_t y, int32_t radius, uint32_t player); /* 0x51D180 (cdecl, four arguments) */
int32_t CC_CDECL S4R_AIMapCell_SearchTable807700_51D1B0(int32_t x, int32_t y, int32_t radius, uint32_t player); /* 0x51D1B0 (cdecl, four arguments) */
int32_t CC_CDECL S4R_AIMapCell_NearestSameCount_51DA40(int32_t *out, int32_t x, int32_t y, int32_t radius, uint32_t mask); /* 0x51DA40 (cdecl, plain ret) */
int32_t CC_CDECL S4R_AIMapCell_SearchTable807724_Radius8_51D0F0(int32_t x, int32_t y, int32_t radius, uint32_t player); /* 0x51D0F0 (cdecl, four arguments) */
int32_t CC_CDECL S4R_AIMapCell_SearchTable807724_Radius4_51D120(int32_t x, int32_t y, int32_t radius, uint32_t player); /* 0x51D120 (cdecl, four arguments) */
#endif

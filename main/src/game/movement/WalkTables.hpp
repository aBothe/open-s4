/* game/movement/WalkTables.hpp - the global tables of the walkers, shared by CWalking.cpp and the kind overrides
   (CWalkingWorker, CWalkingCatapult, CWalkingShip). The owners of the tables are not known; the names are by use. */
#ifndef S4R_WALKTABLES_HPP
#define S4R_WALKTABLES_HPP

#include "msvc6.h"

/* the cell tables: the original loads a POINTER from each address (mov eax, [0x681CF0]), so the tables are reached
   through it. Bit 0 of the byte is the blocked bit; the word is the cost (0 = closed). */
#define WALK_CELL_FLAGS   (*(uint8_t **)0x00681CF0)
#define WALK_CELL_COST    (*(uint16_t **)0x00681E08)
/* the record number by index (a pointer at 0x9A4124): RecordValue and RecordIndex read it by their argument, which
   is a walker index in the names of those methods; GoalCheck (slot 7) passes a cell index, so the table is per cell
   as far as the listing shows. The records (20 bytes each) are a plain array at 0x9040F8: +0 a dword (low nibble:
   kind), +4 a dword whose low word is the value */
#define WALK_INDEX_RECORD (*(uint16_t **)0x009A4124)
#define WALK_RECORDS      ((uint8_t *)0x009040F8)
/* the width of a row of the cell tables (in cells) */
#define WALK_ROW_WIDTH    (*(int *)0x006829A8)

#endif

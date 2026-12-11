/*
 * CPileManager_Deposit.cpp - 0x41B6F0, the placing of goods around a position (CPileManager.hpp), and its hook entry.
 *
 * The callers (a carrier and a hunter's walk marks, a thief's carried goods) pass a cell (x, y), the kind of goods (value)
 * and a count of one. The original walks a spiral of cell offsets (a table of signed byte pairs, one entry per 4 bytes,
 * from 0x66E625 to 0x678261). Each entry is read twice: the first part at cursor + 0xC8 (dy) and cursor + 0xC7 (dx) adds
 * the goods to a pile of that kind with room; the second part, for the cursors from 0x66E6ED on, at cursor (dy) and cursor - 1
 * (dx) creates a new pile on a free cell. The walk stops when the count is used up or the spiral ends.
 */
#include "s4.h"
#include "game/CPileManager.hpp"
#include "game/CPile.hpp"
#include "game/CellRecordMap.hpp"
#include "game/ObjectIds.hpp"

namespace game::simulation {

namespace {

/* the spiral table: the cursor runs from kSpiralStart to kSpiralEnd in steps of 4 (the table is read at cursor + 0xC8 and
   cursor + 0xC7 in the first part and at cursor and cursor - 1 in the second) */
const uintptr_t kSpiralStart = 0x0066E625;
const uintptr_t kSpiralEnd   = 0x00678261;
/* the second part runs for the cursors from here on */
const uintptr_t kSecondPartStart = 0x0066E6ED;

/* the map width (cells per row; the map is square) and the per-cell tables (pointer variables, one word or byte per cell) */
#define DEP_MAP_WIDTH   GAME_VAR(int, 0x006829A8)
#define DEP_CELL_OBJ    GAME_VAR(uint16_t *, 0x006829A4)  /* the object id of each cell (the id table) */
#define DEP_CELL_REC    GAME_VAR(uint16_t *, 0x00681DFC)  /* the record index of each cell (SETTLER_CELL_IDS) */
#define DEP_CELL_FLAGS  GAME_VAR(uint8_t *, 0x00681CF0)   /* the flag byte of each cell; 0x39 is the blocking mask */
#define DEP_CELL_WORDS  GAME_VAR(uint16_t *, 0x00681E08)  /* the object id word of each cell (OBJ_CELL_WORDS) */
/* 20-byte records by index: +0 the kind (low nibble), +4 the low word used as a test */
#define DEP_RECORDS     0x009040F8
/* 48-byte entries by kind: +0 the dword the kind maps to (CellRecordMap's index) */
#define DEP_KIND_TABLE  0x007D19B4

/* a signed byte of the spiral table */
int8_t SpiralByte(uintptr_t address)
{
    return *reinterpret_cast<const int8_t *>(address);
}

/* the value of a deposit: the goods' value, mapped through the kind's table when the record has a kind (0 = none) */
uint32_t MappedValue(uint32_t value, uint32_t kind)
{
    if (kind == 0)
        return value;
    uint32_t index = *reinterpret_cast<const uint32_t *>(DEP_KIND_TABLE + kind * 48);
    return CellRecordMap::Find(value, index);
}

}

/* 0x41B6F0 (thiscall, four arguments; ret 0x10): see the comment above. x and y are the position, value the kind of goods,
   count the number to place (the callers pass 1). Returns nothing; a count of 0 does nothing, as in the original. */
void CPileManager::DepositNear(int x, int y, int value, int count)
{
    if (count == 0)
        return;
    const int width = DEP_MAP_WIDTH;
    int remaining = count;
    uintptr_t cursor = kSpiralStart;
    do {
        /* first part: a pile of the value in the cell with room (the pile's slot 15 gives its value, the role type 3) */
        int ty = y + SpiralByte(cursor + 0xC8);
        int tx = x + SpiralByte(cursor + 0xC7);
        if ((unsigned)ty < (unsigned)width && (unsigned)tx < (unsigned)width) {
            int cell = ty * width + tx;
            uint16_t objWord = DEP_CELL_OBJ[cell];
            unsigned pileId = objWord != 0 ? CPile::IdIfPile(objWord) : 0;
            if (pileId != 0) {
                uint32_t rec = DEP_RECORDS + DEP_CELL_REC[cell] * 20u;
                uint32_t v = MappedValue((uint32_t)value, *reinterpret_cast<const uint32_t *>(rec) & 0xF);
                ObjectBase *obj = g_objects[pileId];
                CPile *pile = static_cast<CPile *>(obj);
                if (((uint32_t (CC_THISCALL *)(void *))VFUNC(obj, 15))(obj) == v && pile->roleType == 3) {
                    int stored = pile->byte47;
                    if (((int (CC_THISCALL *)(void *))VFUNC(obj, 10))(obj) + stored < 8) {
                        int room = 8 - stored - ((int (CC_THISCALL *)(void *))VFUNC(obj, 10))(obj);
                        int add = room < remaining ? room : remaining;
                        pile->AddAmount(add);
                        remaining -= add;
                    }
                }
            }
        }

        /* second part: a new pile on a free cell (no flag of the blocking mask, no object id, no cell word, a record with
           a non-zero low word at +4); the rest of the count goes into it */
        if (remaining != 0 && cursor >= kSecondPartStart) {
            int ty2 = y + SpiralByte(cursor);
            int tx2 = x + SpiralByte(cursor - 1);
            if ((unsigned)ty2 < (unsigned)width && (unsigned)tx2 < (unsigned)width) {
                int cell = ty2 * width + tx2;
                if ((DEP_CELL_FLAGS[cell] & 0x39) == 0 && DEP_CELL_OBJ[cell] == 0 && DEP_CELL_WORDS[cell] == 0) {
                    uint32_t rec = DEP_RECORDS + DEP_CELL_REC[cell] * 20u;
                    if (*reinterpret_cast<const uint16_t *>(rec + 4) != 0) {
                        uint32_t v = MappedValue((uint32_t)value, *reinterpret_cast<const uint32_t *>(rec) & 0xF);
                        Create(tx2, ty2, (uint8_t)v, remaining, 3, 0, 0, 0, 0);
                        remaining = 0;
                    }
                }
            }
        }

        cursor += 4;
    } while (remaining != 0 && cursor <= kSpiralEnd);
}

}

/* the hook entry (thiscall, four stack arguments) */
void CC_THISCALL S4R_CPileManager_DepositNear(game::simulation::CPileManager *self, int x, int y, int value, int count)
{
    self->DepositNear(x, y, value, count);
}

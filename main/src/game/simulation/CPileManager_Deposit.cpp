/*
 * CPileManager_Deposit.cpp - 0x41B6F0, the placing of goods around a position (CPileManager.hpp), and its hook entry.
 *
 * The callers (a carrier and a hunter's walk marks, a thief's carried goods) pass a cell (x, y), the kind of goods (value)
 * and a count of one. The original walks a spiral of cell offsets (a table of signed byte pairs, one entry per 4 bytes,
 * from 0x66E625 to 0x678261). Each entry is read twice: the first part at cursor + 0xC8 (dy) and cursor + 0xC7 (dx) adds
 * the goods to a pile of that kind with room; the second part, for the cursors from 0x66E6ED on, at cursor (dy) and cursor - 1
 * (dx) creates a new pile on a free cell. The walk stops when the count is used up or the spiral ends.
 */
#include "game/CellOffsetTable.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/Landscape.hpp"
#include "msvc6.h"
#include "game/simulation/CPileManager.hpp"
#include "game/objects/CPile.hpp"
#include "game/map/CellRecordMap.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/CPlayerManager.hpp"

namespace game::simulation {

namespace {

/* the spiral table: the cursor is an offset from the table's first byte (the original's cursor is the address 0x66E6EC +
   offset, from 0x66E625 to 0x678261, in steps of 4); it is read at cursor + 0xC8 and cursor + 0xC7 in the first part and
   at cursor and cursor - 1 in the second */
const int32_t kCursorStart = -0xC7;
const int32_t kCursorEnd   = 0x9B75;
/* the second part runs for the cursors from here on */
const int32_t kSecondPartStart = 1;

/* the map width (cells per row; the map is square) and the per-cell tables (pointer variables, one word or byte per cell) */
/* 48-byte entries by kind: +0 the dword the kind maps to (CellRecordMap's index) */

/* a signed byte of the spiral table */
int8_t SpiralByte(int32_t offset)
{
    return ::game::CellOffsetTable::Spiral()[offset];
}

/* the value of a deposit: the goods' value, mapped through the kind's table when the record has a kind (0 = none) */
uint32_t MappedValue(uint32_t value, uint32_t kind)
{
    if (kind == 0)
        return value;
    uint32_t index = static_cast<uint32_t>(game::CPlayerManager::Info(kind).race);
    return map::CellRecordMap::Find(value, index);
}

}

/* 0x41B6F0 (thiscall, four arguments; ret 0x10): see the comment above. x and y are the position, value the kind of goods,
   count the number to place (the callers pass 1). Returns nothing; a count of 0 does nothing, as in the original. */
void CPileManager::DepositNear(int x, int y, int value, int count)
{
    if (count == 0)
        return;
    const int width = game::map::Landscape::Get().Size();
    int remaining = count;
    int32_t cursor = kCursorStart; /* the spiral is read through SpiralByte */
    do {
        /* first part: a pile of the value in the cell with room (the pile's slot 15 gives its value, the role type 3) */
        int ty = y + SpiralByte(cursor + 0xC8);
        int tx = x + SpiralByte(cursor + 0xC7);
        if ((unsigned)ty < (unsigned)width && (unsigned)tx < (unsigned)width) {
            int cell = ty * width + tx;
            uint16_t objWord = ::game::map::Landscape::Get().ObjectStore()[cell];
            unsigned pileId = objWord != 0 ? CPile::IdIfPile(objWord) : 0;
            if (pileId != 0) {
                uint32_t v = MappedValue((uint32_t)value, ::game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[cell]).OwningPlayer());
                ObjectBase *obj = CObjectList::Instance()[pileId];
                CPile *pile = static_cast<CPile *>(obj);
                if (obj->CallSlot15() == v && pile->roleType == game::simulation::PileRoleType::AnyWhere) {
                    int stored = pile->reservedRoomCount;
                    if (static_cast<int>(obj->CallGetHealth()) + stored < game::simulation::CPile::kCapacity) {
                        int room = game::simulation::CPile::kCapacity - stored - static_cast<int>(obj->CallGetHealth());
                        int add = room < remaining ? room : remaining;
                        pile->AddAmount(add);
                        remaining -= add;
                    }
                }
            }
        }

        /* second part: a new pile on a free cell (no flag of the blocking mask, no object id, no cell word, a record with
           a sector); the rest of the count goes into it */
        if (remaining != 0 && cursor >= kSecondPartStart) {
            int ty2 = y + SpiralByte(cursor);
            int tx2 = x + SpiralByte(cursor - 1);
            if ((unsigned)ty2 < (unsigned)width && (unsigned)tx2 < (unsigned)width) {
                int cell = ty2 * width + tx2;
                if ((game::map::Landscape::Get().CellFlags()[cell] & 0x39) == 0 && ::game::map::Landscape::Get().ObjectStore()[cell] == 0 && ::game::map::Landscape::Get().CellWords()[cell] == 0) {
                    const ::game::map::TileRecord &record = ::game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[cell]);
                    if (record.Sector() != 0) {
                        uint32_t v = MappedValue((uint32_t)value, record.OwningPlayer());
                        Create(tx2, ty2, (uint8_t)v, remaining, 3, 0, 0, 0, 0);
                        remaining = 0;
                    }
                }
            }
        }

        cursor += 4;
    } while (remaining != 0 && cursor <= kCursorEnd);
}

}

/* the hook entry (thiscall, four stack arguments) */
void CC_THISCALL S4R_CPileManager_DepositNear(game::simulation::CPileManager *self, int x, int y, int value, int count)
{
    self->DepositNear(x, y, value, count);
}

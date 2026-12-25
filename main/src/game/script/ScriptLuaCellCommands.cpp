/**
 * @file ScriptLuaCellCommands.cpp
 * @brief Lua commands of the script code that change map cells (namespace game::script): 0x481E50, 0x481EE0, 0x481F80,
 *        0x4820A0, 0x482110, 0x482180, 0x482220, 0x482350 and 0x4825E0 of S4_Main.exe.
 * @details
 *   Each argument is read as in ScriptLuaCommands.cpp: the holder is selected, S4R_LuaCheckArg checks the type, then
 *   lua_getparam and lua_tonumber (or lua_tostring) give the value, truncated by the original's _ftol (a C cast).
 *   All nine return nothing (Lua 3.2 C functions are void).
 *
 *   Cells: the map size is 0x6829A8 (Landscape::SizeGlobal); the cells are MapCell records (4 bytes; the kind at +1, and
 *   the flags byte at +3 is the high byte of word2, read here by its offset). The commands set and clear bit 7 of that byte.
 *   Objects: the tiling object (CTiling::Current, virtual slots 3 to 8), the goal finder (GoalFinder::Current, slots 3 and 4)
 *   and the object table (CObjectList::Instance; the kind byte at +0x0A, the type word at +0x0C, the position dword at +0x18
 *   and the flags byte at +0x20 are guesses by use).
 *   Tables read by address: the ring word table (RingOffsetCount at 0x66E5BE, and the words at 0x66E5B8, 0x66E5BC, 0x66E5C0
 *   and 0x66E5C4 in 4-byte steps), the signed (dx, dy) pairs at 0x66E6EC (dx) and 0x66E6ED (dy), the spiral pairs
 *   (NeighbourStrides::RingSteps, 0x5F8130), the owner table of the cells (one word a cell) at the pointer 0x9A4124, the owner
 *   records of 20 bytes at 0x9040F8 (the owner nibble in the low half of the first byte) and the records of 0x350 bytes from
 *   0x68CFB0 (the byte at +0x38 is the radius of a spiral).
 *   Callees: 0x47F900 (thiscall on the holder, one stack argument, ret 4; not named yet), CBuildingSiteRole::SetCellKindAndTile
 *   and CellProperty::SetRowTagByName (the rebuilt functions; the tag keeps its low byte).
 */

#include "s4.h"
#include "lua/LuaCore.hpp"
#include "game/script/ScriptLuaCellCommands.hpp"

#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/GoalFinder.hpp"
#include "game/map/CellProperty.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/MapCell.hpp"
#include "game/map/NeighbourStrides.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/simulation/CObjectList.hpp"

namespace game::script {

namespace {

/* the virtual slots called here (byte offsets, as the original's [reg + offset]) */
#define SLOT_3 0x0Cu
#define SLOT_4 0x10u
#define SLOT_5 0x14u
#define SLOT_6 0x18u
#define SLOT_7 0x1Cu

/* the flags byte of a cell (+3) and its mark (bit 7) */
#define CELL_FLAGS_BYTE  3u
#define CELL_FLAG_MARK   0x80u
#define OWNER_RECORD_BASE 0x009040F8u
#define OWNER_RECORD_SIZE 20u

/* the object fields of 0x4825E0 (guesses by use) */
#define OBJECT_KIND_BYTE     0x0Au
#define OBJECT_TYPE_WORD     0x0Cu
#define OBJECT_POSITION      0x18u
#define OBJECT_FLAGS_BYTE    0x20u

/* the tables read by address (see the file comment) */
#define RING_LOW_WORDS        0x0066E5B8u /* 4-byte steps: the first offset of the ring of a shape */
#define RING_COUNT_WORDS      0x0066E5BEu /* 4-byte steps: the count of the ring (RingOffsetCount) */
#define RING_HIGH_WORDS       0x0066E5C4u /* 4-byte steps: the end of the ring (before the -1) */
#define RING_OFFSET_BASE      0x0066E6ECu /* 4-byte steps: dx at +0, dy at +1 */
#define SPIRAL_RECORD_BASE    0x0068CFB0u /* 0x350-byte records: the radius byte at +0x38 */
#define SPIRAL_RECORD_SIZE    0x350u
#define SPIRAL_RADIUS_OFFSET  0x38u

typedef void (CC_THISCALL *LuaNameHolderFn)(SLuaHolder *holder, const char *name);
typedef void (CC_THISCALL *Slot2Fn)(void *self, int x, int y);
typedef void (CC_THISCALL *Slot3Fn)(void *self, int x, int y, int z);

/* the Lua state of the script manager (the global at 0x7792A0) */
SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* the Lua argument `index` as an int: selected, type checked, then lua_tonumber and the ftol of the original */
int ArgInt(SLuaHolder *holder, int index)
{
    holder->Select();
    S4R_LuaCheckArg(holder, index);
    return (int)lua::ToNumber(lua::GetParam(index));
}

/* the Lua argument `index` as a string: selected, type checked, then lua_tostring */
const char *ArgString(SLuaHolder *holder, int index)
{
    holder->Select();
    S4R_LuaCheckArg(holder, index);
    return lua::ToString(lua::GetParam(index));
}

/* the function at byte offset `slot` of the object's vtable */
void *VirtualAt(void *obj, uint32_t slot)
{
    void *const *vtable = *reinterpret_cast<void *const *const *>(obj);
    return vtable[slot / 4u];
}

/* the cell array (the map's MapCell records) and the map size (read on each use, as the original does) */
game::map::MapCell *Cells()
{
    return game::map::Landscape::Get().Cells();
}

int MapSize()
{
    return (int)game::map::Landscape::SizeGlobal();
}

/* the flags byte of a cell: the high byte of word2 (+3); not a named member of MapCell yet */
uint8_t &CellFlags(game::map::MapCell &cell)
{
    return reinterpret_cast<uint8_t *>(&cell)[CELL_FLAGS_BYTE];
}

/* the byte and the signed byte at an address (the tables and the object fields) */
uint8_t ByteAt(uintptr_t address)
{
    return *reinterpret_cast<const uint8_t *>(address);
}

int SignedByteAt(uintptr_t address)
{
    return *reinterpret_cast<const int8_t *>(address);
}

/* the word at an address (the ring tables are read as words) */
uint16_t WordAt(uintptr_t address)
{
    return *reinterpret_cast<const uint16_t *>(address);
}

/* the ring offset i: dx and dy (signed bytes) of the (dx, dy) pairs at 0x66E6EC */
int RingOffsetX(int i)
{
    return SignedByteAt(RING_OFFSET_BASE + 4u * (uintptr_t)i);
}

int RingOffsetY(int i)
{
    return SignedByteAt(RING_OFFSET_BASE + 4u * (uintptr_t)i + 1u);
}

/* the cell index of (x, y) on a map of `size` cells (both coordinates already in range) */
int CellIndex(int x, int y, int size)
{
    return y * size + x;
}

/* the object of an id from the object table (CObjectList, one pointer per id) */
uint8_t *ObjectOfId(int id)
{
    return reinterpret_cast<uint8_t *>(game::simulation::CObjectList::Instance()[(unsigned)id]);
}

/* the owner (a word a cell) of the cell index: the table at the pointer 0x9A4124 */
uint16_t OwnerOfCell(int index)
{
    return GAME_VAR(uint16_t *, 0x009A4124u)[index];
}

/* the body shared by 0x481EE0 and 0x482180: the map test is on x - 2 and y - 2 below the map size minus 4; a kind above 8
   takes the slot `high` of the tiling object with (x, y), else the slot `low` */
void CellSlotCommand(int x, int y, uint32_t low, uint32_t high)
{
    const uint32_t size = (uint32_t)MapSize();
    if ((uint32_t)(x - 2) >= size - 4u || (uint32_t)(y - 2) >= size - 4u)
        return;
    const int index = CellIndex(x, y, (int)size);
    const uint8_t kind = static_cast<uint8_t>(Cells()[index].kind);
    void *tiling = game::map::CTiling::Current();
    if (kind > 8)
        ((Slot2Fn)VirtualAt(tiling, high))(tiling, x, y);
    else
        ((Slot2Fn)VirtualAt(tiling, low))(tiling, x, y);
}

} /* namespace */

/* 0x481E50 (cdecl; void): one string argument; a non-empty string goes to 0x47F900 (thiscall on the holder, ret 4) */
void CC_CDECL S4R_LuaCommand_481E50(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    const char *name = lua::ToString(lua::GetParam(1));
    if (name != nullptr && name[0] != '\0')
        ((LuaNameHolderFn)0x0047F900u)(holder, name);
}

/* 0x481EE0 (cdecl; void): two arguments (x, y); the tiling object's slot 3 for a kind above 8, else slot 4 */
void CC_CDECL S4R_LuaCommand_481EE0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int x = ArgInt(holder, 1);
    const int y = ArgInt(holder, 2);
    CellSlotCommand(x, y, SLOT_4, SLOT_3);
}

/* 0x481F80 (cdecl; void): four arguments (x, y, shape, kind); the ring of the shape, offsets 0..count inclusive; each cell
   (x + dx, y + dy) inside the map gets CBuildingSiteRole::SetCellKindAndTile with kind */
void CC_CDECL S4R_LuaCommand_481F80(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int x0 = ArgInt(holder, 1);
    const int y0 = ArgInt(holder, 2);
    const int shape = ArgInt(holder, 3);
    const int kind = ArgInt(holder, 4);

    const int count = (int)game::ai::RingOffsetCount((uint32_t)shape);
    for (int i = 0; i <= count; ++i) {
        const int x = x0 + RingOffsetX(i);
        const int y = y0 + RingOffsetY(i);
        const uint32_t size = (uint32_t)MapSize();
        if ((uint32_t)x < size && (uint32_t)y < size)
            game::roles::buildings::CBuildingSiteRole::SetCellKindAndTile(x, y, kind);
    }
}

/* 0x4820A0 (cdecl; void): two arguments (x, y); the goal finder's slot 3 with (x, y, 0) */
void CC_CDECL S4R_LuaCommand_4820A0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int x = ArgInt(holder, 1);
    const int y = ArgInt(holder, 2);
    void *finder = game::GoalFinder::Current();
    ((Slot3Fn)VirtualAt(finder, SLOT_3))(finder, x, y, 0);
}

/* 0x482110 (cdecl; void): two arguments (x, y); the goal finder's slot 4 with (x, y, 1) */
void CC_CDECL S4R_LuaCommand_482110(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int x = ArgInt(holder, 1);
    const int y = ArgInt(holder, 2);
    void *finder = game::GoalFinder::Current();
    ((Slot3Fn)VirtualAt(finder, SLOT_4))(finder, x, y, 1);
}

/* 0x482180 (cdecl; void): two arguments (x, y); as 0x481EE0 with slots 5 and 6 */
void CC_CDECL S4R_LuaCommand_482180(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int x = ArgInt(holder, 1);
    const int y = ArgInt(holder, 2);
    CellSlotCommand(x, y, SLOT_6, SLOT_5);
}

/* 0x482220 (cdecl; void): two strings; the row tag of the name gets the first byte of the value (the callee keeps the low byte) */
void CC_CDECL S4R_LuaCommand_482220(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const char *name = ArgString(holder, 1);
    const char *value = ArgString(holder, 2);
    if (name != nullptr && value != nullptr)
        game::map::CellProperty::SetRowTagByName(name, (int32_t)(uint8_t)value[0]);
}

/* 0x482350 (cdecl; void): five arguments (x, y, shape, flag, endIsCurrent). The clamped shape (1..0x49) selects the ring
   entries. First pass: bit 7 of the flags is cleared for the in-map cells of the entries lo..hi, where lo is 0 when flag
   is set and the table's first offset otherwise, and hi is the table's end minus one. Second pass: from the clamped shape
   (its low bit when flag is set) in steps of two; the rounds are (clamped - start + 2) / 2. Each round walks the entries
   lo2..hi2 (hi2 is the word at 0x66E5BE of the round when endIsCurrent is set, else the next word minus one). For an
   in-map cell with a kind above 8: the tiling object's slot 7 with (x, y, 1) when the owner nibble is 0, then bit 7 is set. */
void CC_CDECL S4R_LuaCommand_482350(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int x0 = ArgInt(holder, 1);
    const int y0 = ArgInt(holder, 2);
    const int shape = ArgInt(holder, 3);
    const int flag = ArgInt(holder, 4);
    const int endIsCurrent = ArgInt(holder, 5);

    const int clamped = shape < 1 ? 1 : (shape > 0x49 ? 0x49 : shape);
    game::map::MapCell *cells = Cells();

    /* first pass */
    const int lo = (flag == 0) ? (int)WordAt(RING_LOW_WORDS + 4u * (uintptr_t)clamped) : 0;
    const int hi = (int)WordAt(RING_HIGH_WORDS + 4u * (uintptr_t)clamped) - 1;
    if (lo <= hi) {
        for (int i = lo; i <= hi; ++i) {
            const int x = x0 + RingOffsetX(i);
            const int y = y0 + RingOffsetY(i);
            const uint32_t size = (uint32_t)MapSize();
            if ((uint32_t)x < size && (uint32_t)y < size)
                CellFlags(cells[CellIndex(x, y, (int)size)]) &= (uint8_t)~CELL_FLAG_MARK;
        }
    }

    /* second pass: the words of the table at base - 2 (the low end), base (the high end when endIsCurrent) and base + 2
       (the next entry's word, minus one otherwise) */
    const int start = (flag != 0) ? (clamped & 1) : clamped;
    const int rounds = (clamped - start + 2) >> 1;
    for (int round = 0; round < rounds; ++round) {
        const uintptr_t base = RING_COUNT_WORDS + 4u * (uintptr_t)(start + 2 * round);
        const int lo2 = (int)WordAt(base - 2u);
        const int hi2 = (endIsCurrent != 0) ? (int)WordAt(base) : (int)WordAt(base + 2u) - 1;
        if (lo2 > hi2)
            continue;
        for (int i = lo2; i <= hi2; ++i) {
            const int x = x0 + RingOffsetX(i);
            const int y = y0 + RingOffsetY(i);
            const uint32_t size = (uint32_t)MapSize();
            if ((uint32_t)x >= size || (uint32_t)y >= size)
                continue;
            const int index = CellIndex(x, y, (int)size);
            if (static_cast<uint8_t>(Cells()[index].kind) <= 8)
                continue;
            const uint16_t owner = OwnerOfCell(index);
            if ((ByteAt(OWNER_RECORD_BASE + OWNER_RECORD_SIZE * (uintptr_t)owner) & 0x0Fu) == 0u) {
                void *tiling = game::map::CTiling::Current();
                ((Slot3Fn)VirtualAt(tiling, SLOT_7))(tiling, x, y, 1);
            }
            CellFlags(cells[index]) |= CELL_FLAG_MARK;
        }
    }
}

/* 0x4825E0 (cdecl; void): one argument (an object id). For an object of kind 8: the radius N is the byte at +0x38 of the
   record 0x350 * e (e = 83 * (low nibble of the flags byte) + the type word), and the 3 * N * (N + 1) + 1 spiral cells
   around its position (the low word x, the signed high word y) get bit 7 of their flags. No bounds test, as the original. */
void CC_CDECL S4R_LuaCommand_4825E0(void)
{
    SLuaHolder *holder = CurrentLuaHolder();
    const int id = ArgInt(holder, 1);
    if (id <= 0 || id >= 0x10000)
        return;
    uint8_t *obj = ObjectOfId(id);
    if (obj == nullptr || obj[OBJECT_KIND_BYTE] != 8)
        return;

    const uint32_t owner = obj[OBJECT_FLAGS_BYTE] & 0x0Fu;
    const uint32_t e = 83u * owner + (uint32_t)*reinterpret_cast<const uint16_t *>(obj + OBJECT_TYPE_WORD);
    const uint32_t radius = ByteAt(SPIRAL_RECORD_BASE + SPIRAL_RECORD_SIZE * (uintptr_t)e + SPIRAL_RADIUS_OFFSET);
    const int count = (int)(3u * radius * (radius + 1u) + 1u);

    const uint32_t position = *reinterpret_cast<const uint32_t *>(obj + OBJECT_POSITION);
    const int x = (int)(position & 0xFFFFu);
    const int y = (int)(int16_t)(position >> 16);

    const game::map::NeighbourStrides::RingStep *spiral = game::map::NeighbourStrides::RingSteps();
    game::map::MapCell *cells = Cells();
    for (int k = 0; k < count; ++k) {
        const int index = (y + spiral[k].dy) * MapSize() + (x + spiral[k].dx);
        CellFlags(cells[index]) |= CELL_FLAG_MARK;
    }
}

} /* namespace game::script */

/**
 * @file ScriptNamedRangeNatives.cpp
 * @brief Lua C function that stores clamped arguments into the per-player range tables (namespace game::script), 0x50F800.
 * @details
 *   Layout of the original's data (all guesses of meaning; the addresses are exact):
 *     - range table 0x5F6D48: 23 entries of 12 bytes {owner pointer (the original's address; the object is CAIPlayerSlotTable::ColumnObject), min, max}; the owner's name is the word at owner + 0x14;
 *     - three tables of 9 rows x 95 words (row stride 380 bytes): 0x805FB0 (argument 3), 0x80600C (argument 5), 0x806068
 *       (argument 4). Row = player (1 to 8), column = the index of the range entry.
 *   The Lua name of the command is not known; the function is named after what it stores.
 */

#include "game/ai/config/CAIConfigIntEx.hpp"
#include "game/ai/CAIPlayerSlotTable.hpp"
#include "s4.h"
#include "game/CPlayerManager.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptIntArgument.hpp"
#include "game/script/ScriptNamedRangeNatives.hpp"
#include "game/script/SLuaHolder.hpp"

namespace game::script {

namespace {

/* the range table of 23 entries (12 bytes each), 0x5F6D48 up to and including 0x5F6E50 */
const uintptr_t kRangeTable = 0x005F6D48u;
constexpr int kRangeCount = 23;
/* the three tables: row stride 95 words, the owner's name at +0x14 */
constexpr uintptr_t kRowStride = 95u * 4u;
constexpr uintptr_t kOwnerNameOffset = 0x14u;

SLuaHolder *CurrentLuaHolder()
{
    return CGameScriptManager::OfGameRun()->lua;
}

/* row r of the first player slot; the same row of player p lies p slots further on */
uintptr_t SlotRow(int r)
{
    return reinterpret_cast<uintptr_t>(game::ai::CAIPlayerSlotTable::Instance().slots[0].rows[r]);
}

/* the words of range entry i: [0] owner, [1] min, [2] max */
const uint32_t *RangeEntry(int i)
{
    return reinterpret_cast<const uint32_t *>(kRangeTable + 12u * static_cast<uintptr_t>(i));
}

/* the name of an owner (0 when there is none) */
const char *OwnerName(const void *owner)
{
    return *reinterpret_cast<const char *const *>(reinterpret_cast<uintptr_t>(owner) + kOwnerNameOffset);
}

/* the word of a table at a player row (1 to 8) and a column */
int32_t &TableWord(uintptr_t table, int row, int column)
{
    return *reinterpret_cast<int32_t *>(table + kRowStride * static_cast<uintptr_t>(row) + 4u * static_cast<uintptr_t>(column));
}

/* an optional integer argument: -1 when it is not a number; a negative truncated value becomes -2 (0x50FA10) */
int32_t OptionalIntArgument(int index)
{
    const int value = lua::Lua2C(index);
    if (lua::IsNumber(value) == 0) {
        return -1;
    }
    const int32_t number = TruncateLikeFtol(lua::GetNumber(value));
    return number >= 0 ? number : -2;
}

/* a value clamped to [min, max]; negative values (the -1 and -2 markers) are kept (0x50F960) */
int32_t ClampToRange(int32_t value, int32_t min, int32_t max)
{
    if (value < 0) {
        return value;
    }
    if (value < min) {
        return min;
    }
    if (value > max) {
        return max;
    }
    return value;
}

}

/* 0x50F800 (cdecl, plain ret, no results): see the header. */
void CC_CDECL S4R_LuaSetNamedRangeRow(void)
{
    CurrentLuaHolder()->Select();
    const int32_t player = TruncateLikeFtol(lua::GetNumber(lua::Lua2C(1)));
    if (player != 0) {
        if (static_cast<uint32_t>(player) - 1u > 7u) {
            return;
        }
        if (game::CPlayerManager::Team(player) <= 0) {
            return;
        }
    }

    const char *name = lua::GetString(lua::Lua2C(2));
    if (name == nullptr || *name == '\0') {
        return;
    }

    /* the first entry whose owner's name is the argument (case ignored) */
    int column = -1;
    int32_t min = 0;
    int32_t max = 0;
    for (int i = 0; i < kRangeCount; ++i) {
        const uint32_t *entry = RangeEntry(i);
        if (entry[0] == 0) {
            continue;
        }
        const char *ownerName = OwnerName(&game::ai::CAIPlayerSlotTable::ColumnObject(i));
        if (ownerName == nullptr) {
            continue;
        }
        if (crt_stricmp(name, ownerName) == 0) {
            column = i;
            min = static_cast<int32_t>(entry[1]);
            max = static_cast<int32_t>(entry[2]);
            break;
        }
    }
    if (column < 0) {
        return;
    }

    /* the three values: argument 3, then 4, then 5 are read (0x50FA10 each), clamped to the entry's range */
    int32_t arg3 = OptionalIntArgument(3);
    int32_t arg4 = OptionalIntArgument(4);
    int32_t arg5 = OptionalIntArgument(5);
    arg3 = ClampToRange(arg3, min, max);
    arg5 = ClampToRange(arg5, min, max);
    arg4 = ClampToRange(arg4, min, max);
    if (arg3 >= 0) {
        if (arg5 == -1) {
            arg5 = arg3;
        }
        if (arg5 >= 0 && arg4 == -1) {
            arg4 = arg5;
        }
    }
    if (!(arg4 >= 0 && arg5 >= 0 && arg3 >= 0)) {
        return;
    }

    /* player 0 writes every player's row; otherwise the player's row is written */
    const int firstRow = (player != 0) ? player : 1;
    const int lastRow = (player != 0) ? player : 8;
    for (int row = firstRow; row <= lastRow; ++row) {
        TableWord(SlotRow(1), row, column) = arg3;
        TableWord(SlotRow(2), row, column) = arg5;
        TableWord(SlotRow(3), row, column) = arg4;
    }
}

}

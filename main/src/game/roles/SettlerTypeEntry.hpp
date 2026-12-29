/* game/roles/SettlerTypeEntry.hpp - the 44-byte entry of the settler type table at 0x72E148 (guess: the name is from the use;
   the table is the goal table of the roles, GoalTable::Table). One entry per settler type and race: index = type + 70 * race.
   Entry k is at 0x72E148 + 44 * k. Offsets with a name are read by the settler roles and the info classes; the others are
   not named yet. */
#ifndef S4R_GAME_ROLES_SETTLERTYPEENTRY_HPP
#define S4R_GAME_ROLES_SETTLERTYPEENTRY_HPP

#include <stddef.h>
#include "msvc6.h"

namespace game {
namespace roles {

/* the storage of game::roles::SettlerTables, which holds the entries (here so that At() is inline without its header) */
inline uint8_t *SettlerTablesStorage()
{
    alignas(4) static uint8_t storage[0x3CDC];
    return storage;
}

struct SettlerTypeEntry {
    uint8_t roleType;          /* +0x00: the role type byte (GoalTable: the role type byte first) */
    uint8_t pad01;             /* +0x01 */
    uint8_t maxHealth;         /* +0x02: the health cap of the type (the settler's maximal hitpoints) */
    uint8_t towerGoal;         /* +0x03: the goal byte read by CTowerSoldier (the goal of the settler type) */
    uint8_t goalReduction;     /* +0x04: the reduction of the goal check, read from the entry of type 44 of each race */
    uint8_t sectorGoal;        /* +0x05: the goal of the sector search (SectorTables); 0 for none */
    uint8_t pileSlotArg;       /* +0x06: the first argument of 0x40EE20 (read by CFarmBuildingRole) */
    uint8_t damageFactor;      /* +0x07: the factor of the soldier's base damage (CSoldierRole) */
    uint8_t pad08[4];          /* +0x08 */
    uint32_t recordAddress;    /* +0x0C: the address of the record of the type (a dword, table 0x72E154); its bytes +0x0D and +0x0E
                                  are the cell offsets of the record (CFarmBuildingRole) */
    uint8_t pad10[0x0C];       /* +0x10 */
    uint32_t wordTableAddress; /* +0x1C: the address of the table of words the entry points to */
    uint8_t pad20[0x0C];       /* +0x20: the low nibble is the race of the object (read as a byte by the callers) */

    /* the entry k of the table at 0x72E148 (index = type + 70 * race) */
    static SettlerTypeEntry &At(unsigned index) { return reinterpret_cast<SettlerTypeEntry *>(SettlerTablesStorage() + 0x94)[index]; }

    /* the record that recordAddress points to (zero-extended to a pointer, as the original reads it) */
    uint8_t *Record() const { return reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(recordAddress)); }
    /* the signed cell offsets of the record (+0x0D, +0x0E): from a footprint's cell to the settler's */
    int RecordOffsetX() const { return static_cast<int8_t>(Record()[0x0D]); }
    int RecordOffsetY() const { return static_cast<int8_t>(Record()[0x0E]); }
    /* the record's third dword: the test of a cell a plant can go on (cdecl x, y, 0; nonzero accepts); null for none */
    typedef int32_t (CC_CDECL *PlantCellFn)(int32_t x, int32_t y, int32_t unused);
    PlantCellFn PlantCellTest() const { return *reinterpret_cast<const PlantCellFn *>(Record() + 8); }
    /* the words that wordTableAddress points to */
    uint8_t *WordTable() const { return reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(wordTableAddress)); }
};

static_assert(sizeof(SettlerTypeEntry) == 44, "a settler type entry is 44 bytes");
static_assert(offsetof(SettlerTypeEntry, maxHealth) == 0x02, "health cap at +0x02");
static_assert(offsetof(SettlerTypeEntry, towerGoal) == 0x03, "tower goal at +0x03");
static_assert(offsetof(SettlerTypeEntry, sectorGoal) == 0x05, "sector goal at +0x05");
static_assert(offsetof(SettlerTypeEntry, pileSlotArg) == 0x06, "pile slot argument at +0x06");
static_assert(offsetof(SettlerTypeEntry, damageFactor) == 0x07, "damage factor at +0x07");
static_assert(offsetof(SettlerTypeEntry, recordAddress) == 0x0C, "record address at +0x0C");
static_assert(offsetof(SettlerTypeEntry, wordTableAddress) == 0x1C, "word table address at +0x1C");

}
}

#endif

/* game/animals/CAnimalManager.hpp - the animal manager (global at 0x68CDB8; no RTTI: a guess from the code),
   see s4.h. Only the members the rebuilt code uses are named; the rest of its fields are not rebuilt yet. */
#ifndef S4R_CANIMALMANAGER_HPP
#define S4R_CANIMALMANAGER_HPP

#include "game/animals/AnimalKind.hpp"
#include "game/map/CTilingState.hpp"
#include "msvc6.h"
#include "util/DwordVector.hpp"
#include "game/animals/CAnimalQuotas.hpp"
#include "util/BlockPool.hpp"
#include "util/CRandom.hpp"

namespace io { class CMapFile; }

namespace game {
namespace animals {

class CAnimalManager {
public:
    static CAnimalManager &Instance() { return s_instance; }
    static CAnimalManager s_instance; /* 0x68CDB8 in the exe; a variable of the rebuild now (engine/MovedGlobals.cpp) */
    /* the map level table at 0x86ADBC: a byte per cell (64 wide in the view spawns); above 100 takes a view spawn */
    static uint8_t *MapLevel() { return ::game::map::CTilingState::Instance().BlockLevels(); }
    /* 0x68C9A4: the animal kinds, 0x28 bytes each (count at +0x10, limit at +0x18) */
    static uint8_t *KindRecords() { return reinterpret_cast<uint8_t *>(AnimalKind::Kinds()) + 4; }
    /* 0x4157E0 (fastcall): frees the quota object and the two lists (17 entries each, +0x60 and +0xA4) */
    void Clear();
    /* 0x414C80 (thiscall, no arguments; ret 0; returns this): the constructor. The pool is made first (0x588820). If the rest
       throws (only ClearBlocks can), the five lists of cells124..cells164 are freed and then the pool is released. The
       original stores an uninitialised stack byte in each list's allocator byte; zero is stored here (the byte is not used). */
    CAnimalManager *Construct();
    /* 0x414DA0 (thiscall, no arguments; ret 0): the destructor body: Clear, the five lists are freed (cells164 first),
       then the pool is released (0x588870). The same unwinding as Construct when Clear throws. */
    void Destruct();
    /* frees the buffers of cells164, cells154, cells144, cells134 and cells124, in that order (0x417DB0 of each) */
    void FreeCellLists();
    /* 0x415870 (thiscall, no arguments; ret 0): zeroes the two blocks of nine dwords at +0x18 and +0x3C (block18, block3C) */
    void ClearBlocks();
    /* 0x415050 (thiscall, one stack argument: the chunk file; ret 4): loads the animals of a save (chunk 0xA5, the text of
       SaveGameWriter::SaveAnimals) after ClearBlocks. The original's trace line calls it "DecoObjMgr load". */
    void Load(io::CMapFile &file);
    /* 0x416390 (fastcall): the animal settings of the config (the sections of the kinds and the effects), the
       kind and effect tables, the lists by land type */
    void LoadAnimalData();
    /* 0x415340 (fastcall): the initialiser of the animals of a map (the settings, the cell lists, the quota object,
       the counts); the cell tests are in CAnimalManager_Init.cpp */
    void Initialise();
    /* 0x4177F0 (thiscall, three arguments): the cell (x, y) or one of its six neighbours (the offsets at 0x5F7F68)
       is of the kind test (MatchesCell). The bounds are checked against +0x11C for y and +0x120 for x (kept as in
       the original: the two are the map's cell width and height, so they only match on square maps). */
    bool HasNearCell(int test, int x, int y);
    /* 0x415890 (thiscall, three arguments: x, y, the kind): when the cell is free, the animal is created by the
       original creation (0x417240), the counts go up; returns the creation's result */
    int PlaceAnimal(int x, int y, int kind);
    /* 0x415C70 (thiscall, three arguments: the kind, the block x, the block y): the first free cell of the block
       (the inner cells 1..14 of the 16x16 block) gets an animal of the kind */
    void PlaceInBlock(int kind, int blockX, int blockY);
    /* 0x415970 (thiscall, one argument: the object id): the animal leaves the manager (CAnimalManager_Remove.cpp) */
    void Remove(int id);
    /* 0x4159E0 (thiscall, three arguments: the kind, the block x, the block y): two random draws give a start cell
       in the block; the cells are scanned with wraparound and the first one that passes the terrain and the
       neighbour tests takes the animal */
    void PlaceRandomInBlock(int kind, int blockX, int blockY);
    /* 0x415D50 (thiscall, three arguments: the kind, x, y): when the cell has more than two cell groups around it,
       the midpoint between the building of the cell's record and the next one of its chain (or of a neighbour)
       takes an animal if the cell is free and of the right terrain */
    void PlaceNearObjects(int kind, int x, int y);
    /* 0x415E80 (thiscall, no arguments): the animal step of a tick (CAnimalManager_Update.cpp) */
    void Update();
    /* 0x417070 (thiscall, two arguments: x, y): the placement step for one cell of the 64-wide grid: the mode from
       the cell's record, a kind from the mode's list, then one of the placement functions (guessed name) */
    void Spawn(int x, int y);
    /* 0x4172D0 (thiscall, no arguments): a view spawn: a cell near the middle of the screen (GetClosestMapPoint) with
       two draws of the view generator; the cell's map level above 100 gives SpawnKindAt there */
    void ViewSpawnCells();
    /* 0x417590 (thiscall, no arguments): the other view spawn: the 16x16 block near the middle of the screen; the first
       cell of the block (in row order, after the draws) that is not flagged and has a terrain above the fish minimum
       gets a kind 15 animal (PlaceKind) */
    void ViewSpawnBlock();
    /* 0x4173C0 (thiscall, two arguments: x, y of a block): a kind from the list of the view kinds (tableA[7], or kind 11
       in about 1 of 100 cases) placed in a 5x5 area of the block, when every word of that area passes the test */
    void SpawnKindAt(int x, int y);
    /* 0x415910 (thiscall, four arguments: x, y, n, kind): the cell (x, y) of the map (both below the map width), the
       kind's table count and the virtual method at slot 8 of game::CEffects (PlaceEntry, 0x4A38F0, rebuilt in CEffects.cpp).
       Returns its result */
    int PlaceKind(int x, int y, int n, int kind);
    /* 0x416230 (thiscall, two arguments: x, y; ret 8): the packed cell (y << 16) | x is in cells154 (the scan of its
       dwords from first to last) */
    bool IsInCells154(int x, int y);
    /* 0x416050 (thiscall, two arguments: x, y; ret 8): the same scan as IsInCells154, over cells134 (first +0x138, last +0x13C) */
    bool IsInCells134(int x, int y);
    /* 0x416140 (thiscall, two arguments: x, y; ret 8): the same scan, over cells144 (first +0x148, last +0x14C) */
    bool IsInCells144(int x, int y);
    /* 0x415FE0 (thiscall, four arguments; ret 0x10): forwards the four arguments to the quota object's method at 0x413FB0
       (CAnimalQuotas::ContinueAnimalMove) and returns 0 */
    int CountQuota4(int effect, int unusedFirstArgument, int unusedSecondArgument, int stepAndDirection);
    /* 0x416010 (thiscall, two arguments: x, y; ret 8): when the quota object exists, CountRandomKind (x, y) is taken and the
       message (7, 1, 0, (x << 16) | count, y) goes to the object at CLogic +0x20 (slot 3). The name is a guess. */
    void CountQuotaAndNotify(int x, int y);
    /* 0x417860 (thiscall, no arguments; ret 0): min(amountButterfly, the size of cells124) draws of the view generator: each
       picks a packed cell (x low word, y high word) of cells124; when CountRandomKind (x, y) is nonzero, a second draw gives a
       subtype (seed >> 16) % 20 and the message (7, subtype, 0, (x << 16) | count, y) goes to CLogic +0x20 (slot 3). The name
       is a guess from amountButterfly. */
    void SpawnButterflies();
    /* 0x417980 (thiscall, no arguments; ret 0): the birds, from the list cells144 with amountBirds (CAnimalManager_Quota.cpp) */
    void SpawnBirds();
    /* 0x417AE0 (thiscall, no arguments; ret 0): the seagulls, from cells154 with amountSeagull */
    void SpawnSeagulls();
    /* 0x417C40 (thiscall, no arguments; ret 0): the ducks, from cells164 with amountDuck (no test; CountKind17) */
    void SpawnDucks();

    util::BlockPool pool;               /* +0x00: the block pool of the animal objects */
    uint32_t        block18[9];         /* +0x18: zeroed by ClearBlocks (0x415870); meaning not known */
    uint32_t        block3C[9];         /* +0x3C: zeroed by ClearBlocks; meaning not known */
    /* the lists of the kinds (+0x60) and of the effects (+0xA4) by land type; 17 entries each (vectors of dwords) */
    util::DwordVector *tableA[17];      /* +0x60 */
    util::DwordVector *tableB[17];      /* +0xA4 */
    int             plainTrees;         /* +0xE8 */
    int             lightTrees;         /* +0xEC */
    int             deepTrees;          /* +0xF0 */
    int             landPop;            /* +0xF4 */
    int             animalCount;        /* +0xF8: the animal objects (counted by the initialiser) */
    int             nonHuntCount;       /* +0xFC: the animals whose kind is not huntable */
    int             maxAnimals;         /* +0x100 */
    int             huntMax;            /* +0x104: the animals allowed when the hunt percent is taken off */
    int             maxMystic;          /* +0x108 */
    int             amountButterfly;    /* +0x10C (scaled by the map size) */
    int             amountBirds;        /* +0x110 (scaled) */
    int             amountSeagull;      /* +0x114 (scaled) */
    int             amountDuck;         /* +0x118 */
    int             cellsX;             /* +0x11C: the map width in 16x16 blocks (set by the initialiser) */
    int             cellsY;             /* +0x120: the map height in blocks */
    util::DwordVector cells124;         /* +0x124: packed cells (x, y) of the block cells with an animal object */
    util::DwordVector cells134;         /* +0x134: packed blocks (x, y) with test 12 */
    util::DwordVector cells144;         /* +0x144: packed cells with test 2 */
    util::DwordVector cells154;         /* +0x154: packed cells with tests 7 (and 0xD) or 0xD */
    util::DwordVector cells164;         /* +0x164: not filled by the initialiser */
    int             counter174;         /* +0x174: the animal update's counter (set to 0 here) */
    int             fishMin;            /* +0x178 */
    util::CRandom   viewRandom;         /* +0x17C: the generator of the view spawns (its own, not the game's) */
    CAnimalQuotas  *quotas;             /* +0x184 */
};

static_assert(offsetof(CAnimalManager, block18) == 0x18, "block18");
static_assert(offsetof(CAnimalManager, block3C) == 0x3C, "block3C");
static_assert(offsetof(CAnimalManager, tableA) == 0x60, "tableA");
static_assert(offsetof(CAnimalManager, tableB) == 0xA4, "tableB");
static_assert(offsetof(CAnimalManager, plainTrees) == 0xE8, "plainTrees");
static_assert(offsetof(CAnimalManager, maxAnimals) == 0x100, "maxAnimals");
static_assert(offsetof(CAnimalManager, amountDuck) == 0x118, "amountDuck");
static_assert(offsetof(CAnimalManager, fishMin) == 0x178, "fishMin");
static_assert(offsetof(CAnimalManager, cellsX) == 0x11C, "cellsX");
static_assert(offsetof(CAnimalManager, animalCount) == 0xF8, "animalCount");
static_assert(offsetof(CAnimalManager, huntMax) == 0x104, "huntMax");
static_assert(offsetof(CAnimalManager, cells124) == 0x124, "cells124");
static_assert(offsetof(CAnimalManager, counter174) == 0x174, "counter174");
static_assert(offsetof(CAnimalManager, quotas) == 0x184, "quotas");
static_assert(sizeof(CAnimalManager) == 0x188, "CAnimalManager size");

}
}

/* the hook entries (fastcall, the manager in ECX) */
void CC_FASTCALL S4R_CAnimalManager_Clear(game::animals::CAnimalManager *self);
game::animals::CAnimalManager *CC_THISCALL S4R_CAnimalManager_Construct(game::animals::CAnimalManager *self); /* 0x414C80 (ret 0) */
void CC_THISCALL S4R_CAnimalManager_Destruct(game::animals::CAnimalManager *self); /* 0x414DA0 (ret 0) */
void CC_THISCALL S4R_CAnimalManager_ClearBlocks(game::animals::CAnimalManager *self); /* 0x415870 (thiscall, ret 0) */
void CC_THISCALL S4R_CAnimalManager_Load(game::animals::CAnimalManager *self, io::CMapFile *file); /* 0x415050 (ret 4) */
void CC_FASTCALL S4R_CAnimalManager_LoadAnimalData(game::animals::CAnimalManager *self);
void CC_FASTCALL S4R_CAnimalManager_Initialise(game::animals::CAnimalManager *self);
int CC_THISCALL S4R_CAnimalManager_PlaceAnimal(game::animals::CAnimalManager *self, int x, int y, int kind);
void CC_THISCALL S4R_CAnimalManager_PlaceInBlock(game::animals::CAnimalManager *self, int kind, int blockX, int blockY);
void CC_THISCALL S4R_CAnimalManager_PlaceRandomInBlock(game::animals::CAnimalManager *self, int kind, int blockX, int blockY);
void CC_THISCALL S4R_CAnimalManager_PlaceNearObjects(game::animals::CAnimalManager *self, int kind, int x, int y);
bool CC_THISCALL S4R_CAnimalManager_HasNearCell(game::animals::CAnimalManager *self, int test, int x, int y);
void CC_THISCALL S4R_CAnimalManager_Update(game::animals::CAnimalManager *self);
void CC_THISCALL S4R_CAnimalManager_Remove(game::animals::CAnimalManager *self, int id);
void CC_THISCALL S4R_CAnimalManager_Spawn(game::animals::CAnimalManager *self, int x, int y);
void CC_THISCALL S4R_CAnimalManager_ViewSpawnCells(game::animals::CAnimalManager *self);
void CC_THISCALL S4R_CAnimalManager_ViewSpawnBlock(game::animals::CAnimalManager *self);
void CC_THISCALL S4R_CAnimalManager_SpawnKindAt(game::animals::CAnimalManager *self, int x, int y);
int CC_THISCALL S4R_CAnimalManager_PlaceKind(game::animals::CAnimalManager *self, int x, int y, int n, int kind);
bool CC_THISCALL S4R_CAnimalManager_IsInCells154(game::animals::CAnimalManager *self, int x, int y); /* 0x416230 (thiscall, ret 8) */
bool CC_THISCALL S4R_CAnimalManager_IsInCells134(game::animals::CAnimalManager *self, int x, int y); /* 0x416050 (thiscall, ret 8) */
bool CC_THISCALL S4R_CAnimalManager_IsInCells144(game::animals::CAnimalManager *self, int x, int y); /* 0x416140 (thiscall, ret 8) */
int CC_THISCALL S4R_CAnimalManager_CountQuota4(game::animals::CAnimalManager *self, int effect, int unusedFirstArgument, int unusedSecondArgument, int stepAndDirection); /* 0x415FE0 (thiscall, ret 0x10) */
void CC_THISCALL S4R_CAnimalManager_CountQuotaAndNotify(game::animals::CAnimalManager *self, int x, int y); /* 0x416010 (thiscall, ret 8) */
void CC_THISCALL S4R_CAnimalManager_SpawnButterflies(game::animals::CAnimalManager *self); /* 0x417860 (thiscall, ret 0) */
void CC_THISCALL S4R_CAnimalManager_SpawnBirds(game::animals::CAnimalManager *self); /* 0x417980 (thiscall, ret 0) */
void CC_THISCALL S4R_CAnimalManager_SpawnSeagulls(game::animals::CAnimalManager *self); /* 0x417AE0 (thiscall, ret 0) */
void CC_THISCALL S4R_CAnimalManager_SpawnDucks(game::animals::CAnimalManager *self); /* 0x417C40 (thiscall, ret 0) */

#endif

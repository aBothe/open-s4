/* game/buildings/CBuildingLists.hpp - CBuildingLists: the building lists of the shared table at 0x6E4F80 (0x472F4 bytes): per
   player and building type the first building id, the counts {under construction, finished} and the round-robin cursor;
   30 building-site levelling grids per player (BuildingSiteGrid.hpp); the manakopter hall positions; the building pool
   is util::BlockPool (see util/BlockPool.cpp). Functions: CBuildingLists.cpp. */
#pragma once

#include "game/cheats/NonOriginalCheatsFlag.hpp"
#include "msvc6.h"
#include "util/BlockPool.hpp"
#include "game/buildings/BuildingChain.hpp"
#include "game/buildings/BuildingCount.hpp"
#include "game/buildings/BuildingSiteGrid.hpp"
#include "game/buildings/LevellingRating.hpp"
#include "game/map/MapPosition.hpp"

/* CBuildingLists.cpp */

/* The buildings of each player, listed by building type (the object at 0x6E4F80; the name is ours: the class has no
   RTTI). Constructed by 0x423E30, cleared by 0x423EA0, saved by 0x423F30 as "BUILDINGS", loaded by 0x424360.
   A list is doubly linked through the buildings: it starts at first[player][type] and goes on with CBuilding::nextInList
   and prevInList (object ids; 0 ends it). 0x426100 puts a building at the head, 0x426150 takes it out.
   AllocBlock and FreeBlock are the alloc and free of the pool (blocks of 0x68 bytes, sizeof(CBuilding)). */
namespace io {
class CMapFile;
}

namespace game::buildings {
struct CBuildingLists {
    static CBuildingLists &Instance() { return s_instance; }
    static CBuildingLists s_instance; /* 0x6E4F80 in the exe; a variable of the rebuild now */
    /* the grid of a site by its number over all players (CBuildingSiteRole::gridSlot + 30 * player). Not range checked, as in
       the original: a gridSlot of -1 with player 0 gives the grid before the first one. */
    static BuildingSiteGrid &SiteGrid(int32_t slot) { return (&s_instance.siteGrids[0][0])[slot]; }

    static constexpr int kPlayers = 9;            /* player 0 is none */
    static constexpr int kBuildingTypes = 83;
    static constexpr int kSitesPerPlayer = 30;
    static constexpr int kHallsPerPlayer = 20;

    util::BlockPool  pool;                                    /* +0x00: the pool of the building objects */
    int32_t          buildingCount;                           /* +0x18: all buildings (0x424750 allows 4000) */
    /* 0x426100 (thiscall, three stack arguments (player, kind, id), ret 0xC): puts the building id at the head of first[player][kind]
       (index player * 83 + kind). The old head gets prev = id; the new building gets prev = 0 and next = the old head. */
    void PushFront(int player, int kind, uint32_t id);
    /* 0x426150 (thiscall, three stack arguments (player, kind, id), ret 0xC): takes the building id out of first[player][kind]. Its
       previous building (or the list head when it has none) gets the next one; the next building gets the previous one; the
       building's own links are cleared. */
    void TakeOut(int player, int kind, uint32_t id);
    /* 0x424A40 (thiscall, one stack argument: the building id; ret 4): the building leaves its list (TakeOut) and the counts.
       Its object's cursor moves on when the cursor held it; the counter of the owned flag (1 when the role's virtual slot 28
       gives a nonzero value, else 0) goes down by one; buildingCount goes down by one. */
    void Remove(uint32_t id);

    uint32_t         first[kPlayers][kBuildingTypes];         /* +0x1C: object id of the first building, 0 none */
    BuildingCount    counts[kPlayers][kBuildingTypes];        /* +0xBC8 */
    uint32_t         cursor[kPlayers][kBuildingTypes];        /* +0x2320: the building 0x426090 returned last (round robin) */
    uint8_t          chunkRecordsLoading;                                /* +0x2ECC: 1 while LoadChunkRecords (0x426AD0) runs, cleared by Construct (0x423E30); read at 0x43247F */
    BuildingSiteGrid siteGrids[kPlayers][kSitesPerPlayer];    /* +0x2ECD */
    uint8_t          scratchHeights[32][32];                  /* +0x467DB: the wanted heights of a new site (0x426D90) */
    uint8_t          scratchMarks[32][32];                    /* +0x46BDB: the marks of the same square (0x426D90; 0x64 or 0) */
    uint8_t          pad46FDB;
    game::map::MapPosition manakopterHalls[kPlayers][kHallsPerPlayer]; /* +0x46FDC: added by 0x428B90 */
    int32_t          manakopterHallCount[kPlayers];           /* +0x472AC */
    int32_t          manakopterHallTime[kPlayers];            /* +0x472D0: the game's +0x20 value, set by 0x425D50 for a hall */

    /* 0x426D90 (thiscall, six stack arguments; ret 0x18): the wanted-height error of a new site (see CBuildingLists.cpp). */
    uint32_t SiteHeightError(int x, int y, int kind, int owner, int subIndex, int wanted);
    /* 0x427E30 (thiscall, five stack arguments; ret 0x14): the site test of a building (see CBuildingLists.cpp). */
    int32_t SiteFit427E30(int x, int y, int kind, int subIndex, int commit);
    /* 0x428B60 (thiscall, two stack arguments: packed, kind; ret 8): SiteFit427E30 at x = the low word of packed (unsigned),
       y = the high word (signed), subIndex 0x50 and commit 0. The result is the sign test (setg): the low byte is 1 when the
       SiteFit result is above 0, else 0; the upper bits keep the SiteFit result. */
    int32_t SiteFitPacked(uint32_t packed, int kind);
    /* 0x428AE0 (thiscall, one stack argument: the player; ret 4; not virtual): the manakopter hall positions of the player
       (manakopterHalls[player], manakopterHallCount[player]) are tried in order with SiteFitPacked (the player as its kind);
       the first accepted one is tested once more (the result is dropped) and its position is returned. None gives 0. */
    uint32_t FindManakopterHallSite(uint32_t player);
    /* 0x427610 (thiscall, five stack arguments x, y, player, kind, mode; ret 0x14): the site search of a building (see CBuildingLists.cpp). */
    LevellingRating FindSite427610(int x, int y, int player, int kind, int mode);
    /* 0x424750 (thiscall, five stack arguments; ret 0x14): places one building of a kind for a player (see CBuildingLists.cpp). */
    uint32_t PlaceBuilding424750(int x, int y, int player, int kind, int flag);
    /* 0x428B90 (thiscall, two stack arguments: packed position, player; ret 8): adds a manakopter hall, 0 when the player has 20. */
    uint8_t AddManakopterHall(uint32_t packed, int player);
    /* 0x426250 (thiscall, four stack arguments: player, kind, owned flag, delta; ret 0x10): adds delta to the owned (1) or unowned (0) counter of the slot kind + 83*player. */
    void AddToCounter(int player, int kind, uint32_t owned, int32_t delta);
    /* 0x4282D0 (thiscall, two stack arguments: the building id and the new player; ret 8): the building changes its owner. Its
       player and kind (the type word) are read first; a building of the new player is left alone. Otherwise: the old owner's
       counter goes down (AddToCounter with owned 1 and -1), the id leaves the old list (TakeOut), the old owner's statistic
       goes down (CStatistic::RemoveOfKind), the owner nibble of the object becomes the new player, the id goes to the front of
       the new list (PushFront), the new owner's counter goes up and its statistic gets 1 (S4R_Add4B92C0). The original's eax at
       the ret (the statistic's, or the object's) is not kept: the only original caller (ApproachSettler) overwrites it. */
    void ChangeOwner(uint32_t id, int32_t player);
    int FirstObject(int player, int kind); /* 0x426020 (ret 8) */
    BuildingChain BuildingsOf(int player, int kind) { return BuildingChain(static_cast<uint32_t>(FirstObject(player, kind))); }
#if S4R_NON_ORIGINAL_CHEATS
    /* not in the original (the cheat "!cornucopia"): CBuilding::FillGoodPiles for each building of the player */
    void FillGoodPiles(int player);
    /* not in the original (the cheat "!tugurium"): sets the ground of the last SiteHeightError of (x, y) to the wanted
       heights, the work the diggers do on a site */
    void LevelSiteAtOnce(int x, int y);
#endif
    /* 0x428250 (thiscall, two stack arguments: the player and the limit; ret 8): true (al = 1) when the (player, kind) lists of the five
       kinds 0x2E, 0x2F, 0x30, 0x32 and 0x33 hold at least `limit` objects with flag 0x2000000 whose role's byte +0x1D is set (a limit
       of 0 or less is true at once). The name is a guess. The result is returned as the original's eax (see the .cpp). */
    uint32_t ReachedFlaggedCount(int player, int limit);
    /* 0x428390 (thiscall, five stack arguments: player, kind, key, unflaggedCount, flaggedCount; ret 0x14; returns eax): walks the
       list of (player, kind) through nextInList (+0x2A) from FirstObject. Each object of the list gets the checks below; the walk
       ends at a zero id (the result is then 0) or at an id whose object is null or not a building (the result is that id).
       Both counters are cleared first. The object's cell is y * width + x of its point4C (x the low word, y the high word, width at
       0x6829A8); the owner word of that cell (table 0x9A4124) gives a tile record at 0x9040FC + 20 * word, and when the high word of
       the record equals key and the object has a bit of 0x3000000, the counter for bit 0x2000000 is raised: unflaggedCount when the
       bit is clear, flaggedCount when it is set. The original's eax (the id) is returned. The name is a guess. */
    uint32_t CountChainAtKey(int32_t player, int32_t kind, uint32_t key, uint32_t *unflaggedCount, uint32_t *flaggedCount);
    /* 0x426090 (thiscall, two stack arguments: the player and the kind; ret 8): NextObject. The cursor of the pair, cursor[player][kind],
       moves on: the object it holds gives its next id (the word at +0x2A) when it is a building of kind 8 (the byte at +0xA); at the
       end the cursor is refilled from first[player][kind]. Returns the object at the cursor (null when there is none). */
    uint8_t *NextObject(int player, int kind);
    /* 0x426040 (thiscall, two stack arguments: the player and the kind; ret 8): CurrentObject. When the cursor is empty NextObject runs
       first; then the object at the cursor is returned (null when there is none). */
    uint8_t *CurrentObject(int player, int kind);

    /* 0x4261D0 (thiscall, three stack arguments: the player, the kind, the mode; ret 0xC): mode 0 gives the under-construction
       count of the entry, mode 1 the finished count, mode 2 the sum of its two counts;
       any other mode gives 0. The counts are the BuildingCount entries of the object. */
    int32_t CountOf(int player, int kind, int mode);

    /* 0x508AD0 (cdecl, three arguments: the player, the kind, the mode; ret 0): the AI's view of CountOf on this object.
       The original calls 0x4261D0 with the object as this. */
    static uint32_t CountFor(uint32_t player, uint32_t kind, uint32_t mode);

    /* 0x508AF0 (cdecl, two arguments: the player, the kind; ret 0): the object id of the first building of the list, from
       FirstObject on the object at 0x6E4F80 (0 when the list is empty). */
    static uint32_t FirstFor(uint32_t player, uint32_t kind);

    /* 0x4F3120 (cdecl, one argument: the building kind; ret 0): the name of the kind (BUILDING_WOODCUTTERHUT ...), the first
       dword of the 8-byte record at 0x5E9114 + 8 * kind; "<INVALID>" (0x5F4350) for a kind of 83 or more (unsigned). */
    static const char *KindName(uint32_t kind);

    /* 0x428BE0 (thiscall, two stack arguments: the packed position and the player; ret 8): true when a manakopter hall of the
       player lies within HexDistance below 25 of the position (the hall records at +0x46FDC, their count at +0x472AC). */
    bool HasManakopterHallWithin(int packed, int player);
    /* 0x425D50 (thiscall; three stack args x, y, player; ret 0xC): the search half of manakopter hall placement */
    uint32_t FindManakopterSite(int x, int y, int player);

    /* 0x41EF40 (cdecl, one argument: the size; ret 0): a block of the building pool. A nonzero size larger than the block size
       throws "Sizes mismatch."; an empty free list is refilled (0x5888A0); the block is taken from the head; with the debug
       flag it is marked (0x5888E0) and the marked pointer is returned. */
    static void *AllocBlock(int size);

    /* 0x41EFB0 (cdecl, one argument: the block; ret 0): the building pool's free. With the debug flag the block is checked first
       (0x588910, kept original); the block goes to the head of the free list. */
    static void FreeBlock(void *block);

    /* 0x423EA0 (thiscall, no arguments; ret 0): clears buildingCount, first, counts, cursor, the site grids, the scratch grids
       and the manakopter hall records. The pool and chunkRecordsLoading are not touched, as in the original. */
    void Clear();
    /* 0x424360 (thiscall, one stack argument: the map file; ret 4): loads the "BUILDINGS" chunks (0xA2 and 0xB6) of a save
       (CBuildingLists_Load.cpp). */
    void Load(io::CMapFile &file);
    /* 0x423E30 (thiscall, no arguments; ret 0; returns this): the constructor. The pool is initialised (blocks of 0x68 bytes, the size
       of a CBuilding, 0x20 per chunk, no debug), buildingCount is zeroed and Clear runs. The original's one unwind action (state 0,
       during Clear) releases the pool's chunks (0x588870), so Clear is guarded by a msvc6::UnwindGuard in CBuildingLists.cpp. */
    CBuildingLists *Construct();
};

static_assert(offsetof(CBuildingLists, buildingCount) == 0x18, "buildingCount");
static_assert(offsetof(CBuildingLists, first) == 0x1C, "first");
static_assert(offsetof(CBuildingLists, counts) == 0xBC8, "counts");
static_assert(offsetof(CBuildingLists, cursor) == 0x2320, "cursor");
static_assert(offsetof(CBuildingLists, chunkRecordsLoading) == 0x2ECC, "chunkRecordsLoading");
static_assert(offsetof(CBuildingLists, siteGrids) == 0x2ECD, "siteGrids");
static_assert(offsetof(CBuildingLists, scratchHeights) == 0x467DB, "scratchHeights");
static_assert(offsetof(CBuildingLists, scratchMarks) == 0x46BDB, "scratchMarks");
static_assert(offsetof(CBuildingLists, manakopterHalls) == 0x46FDC, "manakopterHalls");
static_assert(offsetof(CBuildingLists, manakopterHallCount) == 0x472AC, "manakopterHallCount");
static_assert(offsetof(CBuildingLists, manakopterHallTime) == 0x472D0, "manakopterHallTime");
static_assert(sizeof(CBuildingLists) == 0x472F4, "CBuildingLists size");
}
int CC_THISCALL S4R_CBuildingLists_FirstObject(game::buildings::CBuildingLists *self, int player, int kind);
uint32_t CC_THISCALL S4R_CBuildingLists_ReachedFlaggedCount(game::buildings::CBuildingLists *self, int player, int limit); /* 0x428250 (ret 8) */
uint8_t *CC_THISCALL S4R_CBuildingLists_NextObject(game::buildings::CBuildingLists *self, int player, int kind); /* 0x426090 (ret 8) */
uint8_t *CC_THISCALL S4R_CBuildingLists_CurrentObject(game::buildings::CBuildingLists *self, int player, int kind); /* 0x426040 (ret 8) */
bool CC_THISCALL S4R_CBuildingLists_HasManakopterHallWithin(game::buildings::CBuildingLists *self, int packed, int player); /* 0x428BE0 (ret 8) */
void *CC_CDECL S4R_CBuildingLists_AllocBlock(int size);
void CC_CDECL S4R_CBuildingLists_FreeBlock(void *block);
void CC_THISCALL S4R_CBuildingLists_PushFront(game::buildings::CBuildingLists *self, int player, int kind, uint32_t id); /* 0x426100 (ret 0xC) */
void CC_THISCALL S4R_CBuildingLists_TakeOut(game::buildings::CBuildingLists *self, int player, int kind, uint32_t id); /* 0x426150 (ret 0xC) */
void CC_THISCALL S4R_CBuildingLists_Remove424A40(game::buildings::CBuildingLists *self, uint32_t id); /* 0x424A40 (ret 4) */
int32_t CC_THISCALL S4R_CBuildingLists_CountOf(game::buildings::CBuildingLists *self, int player, int kind, int mode); /* 0x4261D0 (ret 0xC) */
uint32_t CC_CDECL S4R_CBuildingLists_CountFor(uint32_t player, uint32_t kind, uint32_t mode); /* 0x508AD0 (ret 0) */
uint32_t CC_CDECL S4R_CBuildingLists_FirstFor(uint32_t player, uint32_t kind); /* 0x508AF0 (ret 0) */
const char *CC_CDECL S4R_CBuildingLists_KindName(uint32_t kind); /* 0x4F3120 (ret 0) */
uint32_t CC_THISCALL S4R_CBuildingLists_SiteHeightError426D90(game::buildings::CBuildingLists *self, int x, int y, int kind, int owner, int subIndex, int wanted); /* 0x426D90 (ret 0x18) */
int32_t CC_THISCALL S4R_CBuildingLists_SiteFit427E30(game::buildings::CBuildingLists *self, int x, int y, int kind, int subIndex, int commit); /* 0x427E30 (ret 0x14) */
int32_t CC_THISCALL S4R_CBuildingLists_SiteFitPacked(game::buildings::CBuildingLists *self, uint32_t packed, int kind); /* 0x428B60 (ret 8) */
int32_t CC_THISCALL S4R_CBuildingLists_FindSite427610(game::buildings::CBuildingLists *self, int x, int y, int player, int kind, int mode); /* 0x427610 (ret 0x14) */
uint32_t CC_THISCALL S4R_CBuildingLists_PlaceBuilding424750(game::buildings::CBuildingLists *self, int x, int y, int player, int kind, int flag); /* 0x424750 (ret 0x14) */
uint8_t CC_THISCALL S4R_CBuildingLists_AddManakopterHall428B90(game::buildings::CBuildingLists *self, uint32_t packed, int player); /* 0x428B90 (ret 8) */
uint32_t CC_THISCALL S4R_CBuildingLists_FindManakopterHallSite(game::buildings::CBuildingLists *self, uint32_t player); /* 0x428AE0 (ret 4) */
void CC_THISCALL S4R_CBuildingLists_AddToCounter426250(game::buildings::CBuildingLists *self, int player, int kind, uint32_t owned, int32_t delta); /* 0x426250 (ret 0x10) */
uint32_t CC_THISCALL S4R_CBuildingLists_FindManakopterSite425D50(game::buildings::CBuildingLists *self, int x, int y, int player); /* 0x425D50 (ret 0xC) */
void CC_THISCALL S4R_CBuildingLists_ChangeOwner4282D0(game::buildings::CBuildingLists *self, uint32_t id, int32_t player); /* 0x4282D0 (ret 8) */
uint32_t CC_THISCALL S4R_CBuildingLists_CountChainAtKey428390(game::buildings::CBuildingLists *self, int32_t player, int32_t kind, uint32_t key, uint32_t *unflaggedCount, uint32_t *flaggedCount); /* 0x428390 (ret 0x14) */
/* 0x4B92C0 (thiscall on the object at 0x795938, not a CBuildingLists; three stack args: player, kind, value; ret 0xC): adds the value to two dword counters of the player and kind. */
uint32_t CC_THISCALL S4R_Add4B92C0(void *self, int32_t player, int32_t kind, int32_t value); /* 0x4B92C0 (ret 0xC) */
/* 0x424AF0 (cdecl; three args: index, group, flag; ret 0): the building role factory. Returns the new building role object, 0, or the callee result of the armed path. */
uint32_t CC_CDECL S4R_CreateBuildingRole424AF0(int32_t index, uint32_t group, uint32_t flag); /* the factory of 0x424AF0 */
uint32_t CC_CDECL S4R_CBuildingLists_CreateRole424AF0(int32_t index, uint32_t group, uint32_t flag); /* 0x424AF0 (ret 0) */
/* 0x428D10 (thiscall, no stack args; ret 0): the base constructor of the building role classes; returns the object. */
uint32_t CC_THISCALL S4R_RoleBaseConstruct428D10(void *self); /* 0x428D10 (ret 0) */
/* 0x429A30 (thiscall, no stack args; ret 0): clears the two words at +0x14, +0x16, +0x18, +0x1A and the byte at +0x1C of the object. */
void CC_THISCALL S4R_RoleClearFields429A30(void *self); /* 0x429A30 (ret 0) */
void CC_THISCALL S4R_CBuildingLists_Load(game::buildings::CBuildingLists *self, io::CMapFile *file); /* 0x424360 (ret 4) */
void CC_THISCALL S4R_CBuildingLists_Clear(game::buildings::CBuildingLists *self); /* 0x423EA0 (ret 0) */
game::buildings::CBuildingLists *CC_THISCALL S4R_CBuildingLists_Construct(game::buildings::CBuildingLists *self); /* 0x423E30 (ret 0; returns this) */

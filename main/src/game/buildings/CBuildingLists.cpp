/**
 * @file CBuildingLists.cpp
 * @brief CBuildingLists: the building lists of the shared table at 0x6E4F80
 * @details
 *   Functions: FirstObject (0x426020). FirstFor (0x508AF0, cdecl, player and kind): FirstObject on the object at
 *   0x6E4F80; callers are CAIDarkTribePlayerAI and the recruitment tick. CountOf (0x4261D0, thiscall, three stack
 *   arguments, ret 0xC): mode 0 the under-construction count, 1 the finished count, 2 the sum, else 0; fixed after the
 *   HUD showed +XX counts. CountFor (0x508AD0, cdecl wrapper on the object at 0x6E4F80). HasManakopterHallWithin
 *   (0x428BE0, thiscall, ret 8): true when a manakopter hall of the player is within HexDistance below 25.
 *   The block pool that the building objects use: alloc 0x41EF40 (AllocBlock: the "Sizes mismatch." check, refill and
 *   debug mark through BlockPool::Refill and BlockPool::Mark) and free 0x41EFB0 (FreeBlock: the debug check 0x588910,
 *   kept original, then the head of the free list).
 *   Verification: build; checkrets 0 mismatches; Romans 1 seed traces identical with the hooks left out (7 of 7 lines);
 *   the alloc was hit 19 times in a Romans 1 run (the buildings). CountOf and CountFor: the AI test map hits 186769 and
 *   2958 times. FirstFor and HasManakopterHallWithin: no runtime hit seen (HasManakopterHallWithin is not confirmed as
 *   hit in a run; romans1 seed A/B identical with it skipped).
 */

/* CBuildingLists.cpp - CBuildingLists (CBuildingLists.hpp): FirstObject 0x426020, and the building pool's alloc 0x41EF40 and free 0x41EFB0.
   The pool is the block pool at 0x6E4F80 (the same code as the deco pool, util::BlockPool, with another pool). */
#include "engine/ExeImage.hpp"
#include "game/map/TileRecord.hpp"
#include "s4.h"
#include "UnwindGuard.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/cheats/ChatCheats.hpp"
#include "game/buildings/BuildingFootprint.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "CInputProcessor.hpp"
#include "game/roles/buildings/CBuildingSiteRole.hpp"
#include "game/map/HexDistance.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/roles/buildings/CWorkUpBuildingRole.hpp"
#include "game/roles/buildings/CAnimalRanchRole.hpp"
#include "game/roles/buildings/CProductionBuildingRole.hpp"
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "game/roles/buildings/CCastleRole.hpp"
#include "game/roles/buildings/CBarrackRole.hpp"
#include "game/roles/buildings/CBigTempleRole.hpp"
#include "game/roles/buildings/CDarkTempleRole.hpp"
#include "game/roles/TypedBuildingRole.hpp"
#include "game/statistics/StatisticKindBlock.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/states/CStateGame.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/Landscape.hpp"
#include "game/CPlayerManager.hpp"
#include "engine/CellKind.hpp"
#include "BBSupportImports.h"

using game::BuildingKind;

using game::simulation::ObjectFlags;
using game::buildings::BuildingMaskList;
using game::buildings::BuildingFootprint;
using game::buildings::BuildingSiteGrid;
using game::buildings::CBuildingLists;
using game::buildings::LevellingRating;

/* 0x426020 */
int CBuildingLists::FirstObject(int player, int kind)
{
    return (int)first[player][kind];
}

/* not in the original (the cheat "!cornucopia") */
void CBuildingLists::FillGoodPiles(int player)
{
    for (int kind = 0; kind < kBuildingTypes; kind++) {
        for (uint32_t id = first[player][kind]; id != 0;) {
            auto *const building = static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id]);
            if (building == NULL)
                break;
            id = building->nextInList;
            building->FillGoodPiles();
        }
    }
}

/* 0x423EA0 (thiscall, no arguments; ret 0): the clear of the object. The original zeroes each field group with rep stosd; the
   sizes are the members' sizes (siteGrids covers the gap up to scratchHeights, which the original clears with a final stosw). */
void CBuildingLists::Clear()
{
    buildingCount = 0;
    __builtin_memset(first, 0, sizeof(first));
    __builtin_memset(counts, 0, sizeof(counts));
    __builtin_memset(cursor, 0, sizeof(cursor));
    __builtin_memset(siteGrids, 0, sizeof(siteGrids));
    __builtin_memset(scratchHeights, 0, sizeof(scratchHeights));
    __builtin_memset(scratchMarks, 0, sizeof(scratchMarks));
    __builtin_memset(manakopterHalls, 0, sizeof(manakopterHalls));
    __builtin_memset(manakopterHallCount, 0, sizeof(manakopterHallCount));
    __builtin_memset(manakopterHallTime, 0, sizeof(manakopterHallTime));
}

/* 0x423E30 (thiscall, no arguments; ret 0; returns this): the constructor. Its frame: state -1 during the pool init (0x588820,
   nothing to unwind when it throws), state 0 during Clear, whose one unwind action is the pool's ReleaseChunks (0x588870,
   the object as this). The guard is armed only in that state; it is dismissed when Clear returns. chunkRecordsLoading is zeroed last. */
CBuildingLists *CBuildingLists::Construct()
{
    pool.Init(0x68, 0x20, 0);
    msvc6::UnwindGuard releaseChunks([this] { pool.ReleaseChunks(); });
    buildingCount = 0;
    Clear();
    releaseChunks.Dismiss();
    chunkRecordsLoading = 0;
    return this;
}

namespace {

/* CObjectList: the object of each id (id 0 is none) */
game::simulation::ObjectBase *ObjectOfId(uint32_t id)
{
    return game::simulation::CObjectList::Instance()[id];
}

} /* namespace */

/* 0x426090 (thiscall, two stack arguments: the player and the kind; ret 8): NextObject. See the header. The cursor takes the next id of
   the object it holds when that object is a building of kind 8; otherwise, and at the end of the chain, the first object. */
uint8_t *CBuildingLists::NextObject(int player, int kind)
{
    const uint32_t head = cursor[player][kind];
    game::simulation::ObjectBase *obj = ObjectOfId(head);
    uint32_t next = 0;
    if (obj != nullptr && obj->kind == game::simulation::ObjectKind::Building)
        next = static_cast<game::simulation::CBuilding *>(obj)->nextInList;
    cursor[player][kind] = next;
    if (next == 0)
        cursor[player][kind] = first[player][kind];
    const uint32_t current = cursor[player][kind];
    return current != 0 ? reinterpret_cast<uint8_t *>(ObjectOfId(current)) : nullptr;
}

/* 0x426040 (thiscall, two stack arguments: the player and the kind; ret 8): CurrentObject. See the header. */
uint8_t *CBuildingLists::CurrentObject(int player, int kind)
{
    if (cursor[player][kind] == 0)
        NextObject(player, kind);
    const uint32_t current = cursor[player][kind];
    return current != 0 ? reinterpret_cast<uint8_t *>(ObjectOfId(current)) : nullptr;
}

uint8_t *CC_THISCALL S4R_CBuildingLists_NextObject(CBuildingLists *self, int player, int kind)
{
    uint8_t *result = self->NextObject(player, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint8_t *CC_THISCALL S4R_CBuildingLists_CurrentObject(CBuildingLists *self, int player, int kind)
{
    uint8_t *result = self->CurrentObject(player, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x426100 (thiscall, three stack arguments (player, kind, id), ret 0xC): puts the building id at the head of first[player][kind]
   (index player * 83 + kind, the table of kBuildingTypes kinds). The old head gets prev = id; the new building gets prev = 0 and
   next = the old head (0 when the list was empty); first[player][kind] = id. The leftover eax is not read by the two callers. */
void CBuildingLists::PushFront(int player, int kind, uint32_t id)
{
    game::simulation::CBuilding *building = static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id]);
    building->prevInList = 0;
    uint32_t &head = first[player][kind];
    if (head != 0) {
        game::simulation::CBuilding *old = static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[head]);
        old->prevInList = static_cast<uint16_t>(id);
    }
    building->nextInList = static_cast<uint16_t>(head);
    head = id;
}

/* 0x426150 (thiscall, three stack arguments (player, kind, id), ret 0xC): takes the building id out of first[player][kind]. The
   previous building (or the list head when it has none) gets the next one; the next building gets the previous one; the
   building's own links are cleared. */
void CBuildingLists::TakeOut(int player, int kind, uint32_t id)
{
    game::simulation::CBuilding *building = static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id]);
    const uint16_t prev = building->prevInList;
    const uint16_t next = building->nextInList;
    if (prev != 0) {
        static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[prev])->nextInList = next;
    } else {
        first[player][kind] = next;
    }
    if (next != 0) {
        static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[next])->prevInList = prev;
    }
    building->nextInList = 0;
    building->prevInList = 0;
}

/* 0x424A40 (thiscall, one stack argument: the building id; ret 4). The listing, in order:
   - the object is CObjectList[id]; player = its Player() (the high nibble of byte +0x20); kind = its type word (+0x0C);
   - when cursor[player][kind] equals id, NextObject(player, kind) runs (0x426090, rebuilt), and if the cursor still holds
     id it is set to 0;
   - TakeOut(player, kind, id) (0x426150, rebuilt);
   - owned = (the role at +0x58 gives a nonzero virtual slot 28; the call has no arguments, as in the original, so the slot's
     ret is taken as 0). When owned, the statistic at 0x795938 gets CStatistic::RemoveOfKind (0x4B9330; player, kind, 1);
   - AddToCounter(player, kind, owned, -1) (0x426250, rebuilt), then buildingCount is decremented.
   The object is read without a null check, as in the original (a missing id crashes in both). */
void CBuildingLists::Remove(uint32_t id)
{
    game::simulation::ObjectBase *obj = ObjectOfId(id);
    const int player = static_cast<int>(obj->Player());
    const int kind = static_cast<int>(obj->type);
    if (id == cursor[player][kind]) {
        NextObject(player, kind);
        if (id == cursor[player][kind])
            cursor[player][kind] = 0;
    }
    TakeOut(player, kind, id);

    game::roles::IBuildingRole *role = static_cast<game::simulation::CBuilding *>(obj)->role;
    const uint32_t owned = role->CallKind() != 0 ? 1u : 0u;
    if (owned != 0)
        game::statistics::CStatistic::Instance().RemoveOfKind(player, kind, 1);
    AddToCounter(player, kind, owned, -1);
    --buildingCount;
}

/* 0x4282D0 (thiscall, two stack arguments; ret 8): the thunk of CBuildingLists::ChangeOwner; eax is not kept (see the header) */
void CC_THISCALL S4R_CBuildingLists_ChangeOwner4282D0(CBuildingLists *self, uint32_t id, int32_t player)
{
    self->ChangeOwner(id, player);
    S4R_NO_TAIL_JUMP();
}

/* 0x424A40 (thiscall, one stack argument; ret 4) */
void CC_THISCALL S4R_CBuildingLists_Remove424A40(CBuildingLists *self, uint32_t id)
{
    self->Remove(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x4261D0 (thiscall, three stack arguments; ret 0xC): the under-construction count (mode 0), the finished count (mode 1) or the sum of both
   counts (mode 2) of the player and kind; 0 for another mode. The player and kind are not checked, as in the original. */
int32_t CBuildingLists::CountOf(int player, int kind, int mode)
{
    switch (mode) {
    case 0:
        return counts[player][kind].underConstruction;
    case 1:
        return counts[player][kind].finished;
    case 2:
        return counts[player][kind].underConstruction + counts[player][kind].finished;
    default:
        return 0;
    }
}

/* 0x508AD0 (cdecl, three arguments; ret 0): the same as CountOf on the object at 0x6E4F80 */
uint32_t CBuildingLists::CountFor(uint32_t player, uint32_t kind, uint32_t mode)
{
    return static_cast<uint32_t>(Instance().CountOf(static_cast<int>(player), static_cast<int>(kind), static_cast<int>(mode)));
}

/* 0x508AF0 (cdecl, two arguments; ret 0): FirstObject on the object at 0x6E4F80 */
uint32_t CBuildingLists::FirstFor(uint32_t player, uint32_t kind)
{
    return static_cast<uint32_t>(Instance().FirstObject(static_cast<int>(player), static_cast<int>(kind)));
}

/* 0x428BE0 (thiscall, two stack arguments; ret 8): the packed position is (y << 16) + x; each hall record is a MapPosition.
   The first hall within HexDistance below 25 of the position ends the scan with true. The player index is not checked, as in the original. */
bool CBuildingLists::HasManakopterHallWithin(int packed, int player)
{
    int count = manakopterHallCount[player];
    if (count <= 0)
        return false;
    int px = packed & 0xFFFF;
    int py = packed >> 16;
    for (int i = 0; i < count; i++) {
        const game::map::MapPosition &hall = manakopterHalls[player][i];
        int distance = game::map::HexDistance(hall.X() - px, hall.Y() - py);
        if (distance < 25)
            return true;
    }
    return false;
}

/* 0x41EF40 (cdecl, one argument: the size; ret 0): see CBuildingLists.hpp. The debug mark returns the pointer that
   BlockPool::Mark gives back, as the original does. */
void *CBuildingLists::AllocBlock(int size)
{
    return Instance().pool.AllocBlock(size);
}

/* 0x41EFB0 (cdecl, one argument: the block; ret 0): see CBuildingLists.hpp. The block goes to the head of the free list; the next
   pointer is the block's first dword. */
void CBuildingLists::FreeBlock(void *block)
{
    Instance().pool.FreeBlock(block);
}

int CC_THISCALL S4R_CBuildingLists_FirstObject(CBuildingLists *self, int player, int kind) { return self->FirstObject(player, kind); }

/* 0x423EA0 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CBuildingLists_Clear(CBuildingLists *self)
{
    self->Clear();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x423E30 (thiscall, no arguments; ret 0; returns this) */
CBuildingLists *CC_THISCALL S4R_CBuildingLists_Construct(CBuildingLists *self)
{
    return self->Construct();
}

bool CC_THISCALL S4R_CBuildingLists_HasManakopterHallWithin(CBuildingLists *self, int packed, int player) { return self->HasManakopterHallWithin(packed, player); }

void *CC_CDECL S4R_CBuildingLists_AllocBlock(int size) { return CBuildingLists::AllocBlock(size); }

void CC_CDECL S4R_CBuildingLists_FreeBlock(void *block) { CBuildingLists::FreeBlock(block); }

/* 0x4261D0 */
/* 0x426100 */
void CC_THISCALL S4R_CBuildingLists_PushFront(CBuildingLists *self, int player, int kind, uint32_t id)
{
    self->PushFront(player, kind, id);
    /* not a tail call: a jump at the end would hide this function's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x426150 */
void CC_THISCALL S4R_CBuildingLists_TakeOut(CBuildingLists *self, int player, int kind, uint32_t id)
{
    self->TakeOut(player, kind, id);
    /* not a tail call: a jump at the end would hide this function's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CBuildingLists_CountOf(CBuildingLists *self, int player, int kind, int mode) { return self->CountOf(player, kind, mode); }

/* 0x508AD0 */
uint32_t CC_CDECL S4R_CBuildingLists_CountFor(uint32_t player, uint32_t kind, uint32_t mode) { return CBuildingLists::CountFor(player, kind, mode); }

/* 0x508AF0 */
uint32_t CC_CDECL S4R_CBuildingLists_FirstFor(uint32_t player, uint32_t kind) { return CBuildingLists::FirstFor(player, kind); }

/* 0x4F3120 (cdecl, one argument: the kind; ret 0): the first dword of the 8-byte record at 0x5E9114 + 8 * kind, which is the name
   of the kind; "<INVALID>" (0x5F4350) when the kind is 83 or more (unsigned compare, so a negative kind is invalid too). */
const char *CBuildingLists::KindName(uint32_t kind)
{
    if (kind >= static_cast<uint32_t>(kBuildingTypes))
        return reinterpret_cast<const char *>(EXE_ADDRESS(0x005F4350u));
    return *reinterpret_cast<const char *const *>(static_cast<uintptr_t>(EXE_ADDRESS(0x005E9114u)) + 8u * kind);
}

const char *CC_CDECL S4R_CBuildingLists_KindName(uint32_t kind) { return CBuildingLists::KindName(kind); } /* 0x4F3120 (ret 0) */

/* 0x426D90 (thiscall, six stack arguments x, y, kind, owner, subIndex, wanted; ret 0x18; returns the sum of |height - map| or 1
   when it is zero). Works on the 32x32 scratch grids of this object: scratchHeights (H, +0x467DB) and scratchMarks (G, +0x46BDB),
   cell (X, Y) at [X][Y]. Map: dword entries at [0x6829A0] with stride W = [0x6829A8]; byte 0 is the height, byte 1 the kind.
   Phase 1 copies the 31x31 window around (x, y) into H and sets G to 0 or 100 (border cells, flagged neighbours, foreign objects,
   kind 0x30 cells). Phase 2 writes the wanted height and a flag plane (bytes at +0x469CA and +0x46DCA) for the bits of the record's
   masks; that plane overlaps H and G, so the writes are kept as raw offsets. Phase 3 relaxes the heights of the centres whose mark
   is 1 and repeats while it changes; a neighbour mark of 1, 2 or 100 aborts with 0. Phase 4 returns the sum of |H - map| over the
   interior, or 1 when it is zero. */
uint32_t CBuildingLists::SiteHeightError(int x, int y, int kind, int owner, int subIndex, int wanted)
{
    const int32_t width = game::map::Landscape::Get().Size();
    uint8_t *const map = game::map::Landscape::Get().Bytes();
    uint8_t *const flags = game::map::Landscape::Get().CellFlags();
    const uint16_t *const objectWords = game::map::Landscape::Get().TileIds();

    /* Phase 1: the window. Entries of the map are 4 bytes (height, kind, ...). */
    for (int by = 0; by <= 30; ++by) {
        for (int i = 0; i <= 30; ++i) {
            const int32_t idx = (y - 15 + by) * width + (x - 15 + i);
            scratchMarks[i][by] = 0;
            scratchHeights[i][by] = map[idx * 4];
            if (i == 0 || i == 30 || by == 0 || by == 30) {
                scratchMarks[i][by] = 0x64;
                continue;
            }
            const uint8_t f = flags[idx];
            if ((f & 0x10u) != 0u) {
                scratchMarks[i][by] = 0x64;
                scratchMarks[i + 1][by] = 0x64;
                scratchMarks[i - 1][by] = 0x64;
                scratchMarks[i][by + 1] = 0x64;
                scratchMarks[i][by - 1] = 0x64;
                scratchMarks[i + 1][by + 1] = 0x64;
                scratchMarks[i - 1][by - 1] = 0x64;
                continue;
            }
            if ((f & 0x49u) != 0u) {
                scratchMarks[i][by] = 0x64;
                continue;
            }
            const uint32_t object = objectWords[idx];
            if ((game::map::TileRecord::At(object).OwningPlayer()) != static_cast<uint32_t>(owner)) {
                scratchMarks[i][by] = 0x64;
                continue;
            }
            if (engine::IsInGroup(game::map::Landscape::Get().KindAt(idx), engine::CellKind::Beach)) {
                scratchMarks[i][by] = 0x64;
            }
        }
    }

    /* Phase 2: the record of (kind, subIndex) writes the wanted height and the flag plane (raw offsets, see above). */
    const uint32_t table = static_cast<uint32_t>(game::CPlayerManager::Info(kind).race);
    const uint32_t recordIndex = static_cast<uint32_t>(subIndex) + 83u * table;
    const BuildingFootprint *const record = &BuildingFootprint::At(recordIndex);
    const int32_t shiftX = record->dx;
    const int32_t shiftY = record->dy;
    const uint32_t *const maskBegin = reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(record->heightMask.begin));
    const uint32_t *const maskEnd = reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(record->heightMask.end));
    int32_t element = 0;
    for (const uint32_t *m = maskBegin; m != maskEnd; ++m, ++element) {
        const uint32_t bits = *m;
        if (bits == 0u) {
            continue;
        }
        for (int32_t s = 0; s < 32; ++s) {
            if (((bits >> (31 - s)) & 1u) == 0u) {
                continue;
            }
            const int32_t offset = 32 * (s - shiftX) + (element - shiftY);
            (&scratchHeights[15][15])[offset] = static_cast<uint8_t>(wanted);
            (&scratchMarks[15][15])[offset] = 1;
        }
    }

    /* Phase 3 and 4: relaxation, then the sum. */
    for (;;) {
        bool changed = false;
        for (int Y = 1; Y <= 29; ++Y) {
            for (int X = 1; X <= 29; ++X) {
                if (scratchMarks[X][Y] != 1) {
                    continue;
                }
                scratchMarks[X][Y] = 100;
                const int centre = scratchHeights[X][Y];
                /* Eight neighbour steps in the original order: (dX, dY, below, margin, delta). below: the neighbour is margin
                   lower than the centre and takes centre - delta; otherwise it is margin higher and takes centre + delta. */
                struct Step {
                    int dX;
                    int dY;
                    bool below;
                    int margin;
                    int delta;
                };
                static const Step steps[8] = {
                    {-1, -1, true, 6, 5}, {-1, -1, false, 8, 7}, {0, -1, true, 6, 5}, {0, -1, false, 8, 7},
                    {1, 1, true, 8, 7},   {1, 1, false, 6, 5},   {0, 1, true, 8, 7},  {0, 1, false, 6, 5},
                };
                for (int step = 0; step < 8; ++step) {
                    const Step &st = steps[step];
                    const int nX = X + st.dX;
                    const int nY = Y + st.dY;
                    const int neighbour = scratchHeights[nX][nY];
                    const bool test = st.below ? (centre - neighbour >= st.margin) : (neighbour - centre >= st.margin);
                    if (!test) {
                        continue;
                    }
                    const uint8_t mark = scratchMarks[nX][nY];
                    if (mark > 100) {
                        continue;
                    }
                    if (mark == 0) {
                        scratchMarks[nX][nY] = 1;
                        scratchHeights[nX][nY] = static_cast<uint8_t>(st.below ? centre - st.delta : centre + st.delta);
                        changed = true;
                        continue;
                    }
                    if (mark == 1 || mark == 2 || mark == 100) {
                        return 0; /* 0x42725A: the whole function returns 0 and skips the clear pass */
                    }
                    /* marks 3..99: no change */
                }
            }
        }
        /* clear pass: the interior marks of 1 go back to 0 */
        for (int Y = 1; Y <= 29; ++Y) {
            for (int X = 1; X <= 29; ++X) {
                if (scratchMarks[X][Y] == 1) {
                    scratchMarks[X][Y] = 0;
                }
            }
        }
        if (!changed) {
            break;
        }
    }

    uint32_t sum = 0u;
    for (int Y = 1; Y <= 29; ++Y) {
        for (int X = 1; X <= 29; ++X) {
            const int32_t idx = (y - 15 + Y) * width + (x - 15 + X);
            const int diff = static_cast<int>(scratchHeights[X][Y]) - static_cast<int>(map[idx * 4]);
            sum += static_cast<uint32_t>(diff < 0 ? -diff : diff);
        }
    }
    return sum == 0u ? 1u : sum;
}

/* 0x426D90 (thiscall, six stack arguments; ret 0x18) */
uint32_t CC_THISCALL S4R_CBuildingLists_SiteHeightError426D90(CBuildingLists *self, int x, int y, int kind, int owner, int subIndex, int wanted)
{
    const uint32_t r = self->SiteHeightError(x, y, kind, owner, subIndex, wanted);
    /* not a tail call: a jump at the end would hide this function's ret 0x18 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x427E30 (thiscall, five stack arguments x, y, kind, subIndex, commit; ret 0x14). The site test of a building: returns 0 when the
   square is out of range or the site fails (the height step or 0x424750 fails), a value <= 0 when a cell of the first mask fails
   (the bit index minus 31), and 1 otherwise. The record is 0x6C0880 + 0x350*subIndex: dx and dy are its signed bytes at +0 and +1,
   the first mask list at +0x2D4 and the second at +0x2E4 (dword row masks). Cell = W*row + column, column = x - dx + (31 - bit),
   row = y - dy + element index. The commit (commit == 1) levels the map heights of the site toward the average of the second mask
   and then calls 0x424750; the height writes go through the GfxEngine UpdateWorldPosition import at 0x5C1228. */
int32_t CBuildingLists::SiteFit427E30(int x, int y, int kind, int subIndex, int commit)
{
    const int32_t width = game::map::Landscape::Get().Size();
    if (x < 15 || x > width - 16 || y < 15 || y > width - 16) {
        return 0;
    }
    uint8_t *const flags = game::map::Landscape::Get().CellFlags();
    uint8_t *const map = game::map::Landscape::Get().Bytes();
    const BuildingFootprint *const record = reinterpret_cast<const BuildingFootprint *>(static_cast<uintptr_t>(EXE_ADDRESS(0x006C0880u) + static_cast<uint32_t>(subIndex) * 0x350u));
    const int32_t dx = record->dx;
    const int32_t dy = record->dy;

    /* First mask list (+0x2D4): each set cell must be flag-free (0x5F bits equal 4), and of an accepted kind. */
    {
        const uint32_t *const begin = reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(record->siteMask.begin));
        const uint32_t *const end = reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(record->siteMask.end));
        int32_t row = y - dy;
        for (const uint32_t *e = begin; e != end; ++e, ++row) {
            for (int32_t bit = 31; bit >= 0; --bit) {
                if (((*e >> bit) & 1u) == 0u) {
                    continue;
                }
                const int32_t cell = width * row + (x - dx + (31 - bit));
                if ((flags[cell] & 0x5Fu) != 4u) {
                    return bit - 31;
                }
                const engine::CellKind kind = game::map::Landscape::Get().KindAt(cell);
                if (kind == engine::CellKind::GrassDark) {
                    return bit - 31;
                }
                if (!(engine::IsInGroup(kind, engine::CellKind::Grass) || engine::IsInGroup(kind, engine::CellKind::Desert) || engine::IsInGroup(kind, engine::CellKind::Mud) || kind == engine::CellKind::Beach)) {
                    return bit - 31;
                }
            }
        }
    }

    /* Second mask list (+0x2E4): the average height of its cells. */
    uint32_t sum = 0u;
    uint32_t count = 0u;
    {
        const uint32_t *const begin = reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(record->heightMask.begin));
        const uint32_t *const end = reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(record->heightMask.end));
        int32_t row = y - dy;
        for (const uint32_t *e = begin; e != end; ++e, ++row) {
            for (int32_t bit = 31; bit >= 0; --bit) {
                if (((*e >> bit) & 1u) == 0u) {
                    continue;
                }
                const int32_t cell = width * row + (x - dx + (31 - bit));
                sum += map[cell * 4];
                ++count;
            }
        }
    }
    const int32_t average = count != 0u ? static_cast<int32_t>((sum + count / 2u) / count) : 0;

    if (count != 0u) {
        /* the wanted heights of the site: the owner argument is the kind again (the original pushes it twice) */
        if (SiteHeightError(x, y, kind, kind, subIndex, average) == 0u) {
            return 0;
        }
    }
    if (commit != 1) {
        return 1;
    }

    /* Commit: level the heights until a pass changes nothing. */
    engine::IGfxEngine *const gfx = engine::IGfxEngine::Current();
    for (;;) {
        bool changed = false;
        for (int32_t j = 0; j <= 30; ++j) {
            for (int32_t i = 0; i <= 30; ++i) {
                const int32_t row = y + j - 15;
                const int32_t column = x - 15 + i;
                const int32_t c = width * row + column;
                const int32_t height = map[c * 4];
                const int32_t wanted = scratchHeights[i][j];
                if (wanted == 0 || wanted == height) {
                    continue;
                }
                int32_t newHeight;
                if (height > average) {
                    if (map[(c - width - 1) * 4] == height + 7 || map[(c - width) * 4] == height + 7) {
                        continue;
                    }
                    if (map[(c + width) * 4] == height + 5 || map[(c + width + 1) * 4] == height + 5) {
                        continue;
                    }
                    newHeight = height - 1;
                } else {
                    if (map[(c - width - 1) * 4] == height - 5 || map[(c - width) * 4] == height - 5) {
                        continue;
                    }
                    if (map[(c + width) * 4] == height - 7 || map[(c + width + 1) * 4] == height - 7) {
                        continue;
                    }
                    newHeight = height + 1;
                }
                map[c * 4] = static_cast<uint8_t>(newHeight);
                gfx->UpdateWorldPosition(column, row);
                changed = true;
            }
        }
        if (!changed) {
            break;
        }
    }

    /* 0x424750: S4R_CBuildingLists_PlaceBuilding424750 (thiscall, five stack arguments x, y, kind, subIndex, 1) */
    const uint32_t placed = S4R_CBuildingLists_PlaceBuilding424750(this, x, y, kind, subIndex, 1);
    return placed != 0u ? 1 : 0;
}

/* 0x428B60 (thiscall, two stack arguments packed and kind; ret 8): see CBuildingLists.hpp */
int32_t CBuildingLists::SiteFitPacked(uint32_t packed, int kind)
{
    const int32_t x = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const int32_t r = SiteFit427E30(x, y, kind, 0x50, 0);
    /* setg al: the low byte becomes 1 when r > 0, else 0; the upper bits of r stay */
    return (r & ~0xFF) | (r > 0 ? 1 : 0);
}

/* 0x428AE0 (thiscall, one stack argument: the player; ret 4). See the header. The count is read again before each position, as
   the original does. The position that SiteFitPacked accepts is read again after its second test, and that is the result. */
uint32_t CBuildingLists::FindManakopterHallSite(uint32_t player)
{
    for (int32_t i = 0; i < manakopterHallCount[player]; ++i) {
        const uint32_t packed = static_cast<uint32_t>(static_cast<int>(manakopterHalls[player][i]));
        if (static_cast<uint8_t>(SiteFitPacked(packed, static_cast<int>(player))) == 0)
            continue;
        (void)SiteFitPacked(static_cast<uint32_t>(static_cast<int>(manakopterHalls[player][i])), static_cast<int>(player));
        return static_cast<uint32_t>(static_cast<int>(manakopterHalls[player][i]));
    }
    return 0;
}

/* 0x428B60 (thiscall, ret 8): the hook of CBuildingLists::SiteFitPacked */
int32_t CC_THISCALL S4R_CBuildingLists_SiteFitPacked(CBuildingLists *self, uint32_t packed, int kind)
{
    const int32_t r = self->SiteFitPacked(packed, kind);
    /* not a tail call: a jump at the end would hide this function's ret 8 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x427E30 (thiscall, five stack arguments; ret 0x14) */
int32_t CC_THISCALL S4R_CBuildingLists_SiteFit427E30(CBuildingLists *self, int x, int y, int kind, int subIndex, int commit)
{
    const int32_t r = self->SiteFit427E30(x, y, kind, subIndex, commit);
    /* not a tail call: a jump at the end would hide this function's ret 0x14 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

namespace {

/* memory of the game at fixed addresses (the port reads and writes the globals and the records in place) */
inline uint32_t Peek32(uint32_t address) { return *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(address)); }
inline uint8_t Peek8(uint32_t address) { return *reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(address)); }
inline void Poke8(uint32_t address, uint8_t value) { *reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(address)) = value; }
inline void Poke32(uint32_t address, uint32_t value) { *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(address)) = value; }

/* how much a site has to be levelled, from its height error (0x427D1A..0x427DB5): 1 for 1..0x27, 2 below 0x5A, 3 below 0x96, 4 below 0xDC, 5 below 0x12C,
   6 below 0x186, 7 below 0x1EA, else 8 (unsigned compares; 0 is 2) */
LevellingRating RatingOfHeightError(uint32_t value)
{
    if (value >= 1u && value < 0x28u) {
        return LevellingRating::Least;
    }
    if (value < 0x5Au) {
        return static_cast<LevellingRating>(2);
    }
    if (value < 0x96u) {
        return static_cast<LevellingRating>(3);
    }
    if (value < 0xDCu) {
        return static_cast<LevellingRating>(4);
    }
    if (value < 0x12Cu) {
        return static_cast<LevellingRating>(5);
    }
    if (value < 0x186u) {
        return static_cast<LevellingRating>(6);
    }
    return value < 0x1EAu ? static_cast<LevellingRating>(7) : LevellingRating::Most;
}

} /* namespace */

/* 0x427610 (thiscall, five stack arguments x, y, player, kind, mode; ret 0x14): the site search of a building. A literal
   port of the original's control flow; the original's frame slots are kept as named locals. kind 0x1F and 0x20 are first
   resolved by 0x427DD0 (which gives the kind of the site). The race of the player picks the record (0x68CFB0 + 848 times
   (kind + 83 times race)); the site's first mask list (+0x2D0 ... ) and second (+0x2E4 ...) are scanned bit by bit; a cell
   fails when its owner is not ownerCheck or its kind byte blocks it. The two scans sum the kind bytes of the second list
   (acc) and the result is 0x426D90's height error (when the counter is positive), then 0x424750 places the building and the
   grid of the site is filled from the scratch heights. Returns -1 when the square fails, 0 when no site or placement is
   possible, and a levelling rating 1..8 otherwise (1: the least digging). Unported callees are called at their original addresses. */
LevellingRating CBuildingLists::FindSite427610(int x, int y, int player, int kind, int mode)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());

    /* 0x427621..0x42764E: both coordinates must satisfy (c - 16) < (width - 32), unsigned */
    if (!(static_cast<uint32_t>(x - 16) < width - 32u && static_cast<uint32_t>(y - 16) < width - 32u)) {
        return LevellingRating::Blocked;
    }

    /* 0x427651..0x42769D: the kinds 0x1F and 0x20 are resolved by 0x427DD0 (thiscall, four arguments x, y, player, the kind
       1F gives 0x3A, the kind 20 gives 0x34); its result replaces the kind, and 0 fails */
    bool flagged = false;
    if (kind == static_cast<int>(BuildingKind::Port) || kind == static_cast<int>(BuildingKind::Shipyard)) {
        const uint32_t resolved = S4R_CallSiteKind427DD0(x, y, player, static_cast<int32_t>(kind == 0x1F ? 0x3Au : 0x34u));
        kind = static_cast<int32_t>(resolved);
        if (resolved == 0u) {
            return LevellingRating::Blocked;
        }
        flagged = true;
    }

    /* 0x4276A2..0x4276BE: the owner that the cells must have, and the mode (two less; the owner is then 0) */
    int32_t ownerCheck = player;
    if (mode >= 2) {
        ownerCheck = 0;
        mode -= 2;
    }

    /* 0x4276BE..0x4276F9: the race of the player picks the cls (the result class) and the tag (the allowed-mask) */
    int32_t cls = 0;
    uint32_t tag = 0xAu;
    const uint32_t race = static_cast<uint32_t>(game::CPlayerManager::Info(player).race);
    const uint32_t raceCase = race - 1u;
    if (raceCase <= 3u) {
        if (raceCase == 0u) {
            cls = 2;
            tag = 0x20Au;
        } else if (raceCase == 1u) {
            cls = 1;
            tag = 0x1Au;
        } else if (raceCase == 2u) {
            /* 0x4277CE: this path returns the result of 0x427E30 (thiscall, five arguments x, y, player, kind, mode; ret 0x14) */
            return static_cast<LevellingRating>(S4R_CBuildingLists_SiteFit427E30(this, x, y, player, kind, mode));
        } else {
            cls = 4;
            tag = 0x21Au;
        }
    }

    /* 0x4276F9..0x427713: a kind of the table 0x4262C0 (cdecl, the kind index, true for 7) gives cls 3 and tag 4 */
    if (game::CInputProcessor::RecordKindIsSeven(static_cast<uint32_t>(kind))) {
        cls = 3;
        tag = 4u;
    }

    /* 0x427716..0x427745: the site record of the kind and the race, 848 bytes each, from 0x68CFB0 */
    const uint32_t siteNumber = static_cast<uint32_t>(kind) + 83u * race;
    const BuildingFootprint *const footprint = &BuildingFootprint::At(siteNumber);
    const BuildingMaskList *const list = &footprint->siteMask;  /* the first mask list */

    int32_t acc = 0;             /* [24]: the sum of the kind bytes of the second list, then the size value */
    uint32_t counter = 0u;       /* ebx of the scans: the number of bits taken */
    uint32_t word = 0u;          /* edx of the bit scans */
    const int32_t dx = footprint->dx;
    const int32_t dy = footprint->dy;
    const int32_t start = x - dx - 1;             /* [30]: the first column of a row */
    int32_t bitIdx = start;                       /* esi */
    int32_t row = y - dy;                         /* [44] */
    bool skipAcc = false;                         /* 0x427B41: the acc value is 1 */

    if (!flagged) {
        /* 0x427745..0x42775B: the cell of the origin is free of 0x5F, and its owner is ownerCheck (0x427761..0x42780) */
        const uint32_t cellIndex = width * static_cast<uint32_t>(y) + static_cast<uint32_t>(x);
        if ((game::map::Landscape::Get().CellFlags()[cellIndex] & 0x5Fu) != 0u) {
            return LevellingRating::Blocked;
        }
        const uint16_t cell = game::map::Landscape::Get().TerritoryIndex()[cellIndex];
        if ((game::map::TileRecord::At(cell).OwningPlayer()) != static_cast<uint32_t>(ownerCheck)) {
            return LevellingRating::Blocked;
        }

        /* 0x427786..0x4277F2: the count of the first list (0 when it has no begin); then the virtual slot 0x40 (index 16) of the
           object at 0x5F916C takes (x - dx, y - dy, count, begin, 0x5F); it must return nonzero */
        const uint32_t begin = list->begin;
        int32_t count = 0;
        if (begin != 0u) {
            count = static_cast<int32_t>(list->end - begin) >> 2;
        }
        const uint32_t object = reinterpret_cast<uintptr_t>(game::map::CTiling::Current());
        const uintptr_t vtable = static_cast<uintptr_t>(Peek32(object));
        const uintptr_t fn = reinterpret_cast<uintptr_t>(reinterpret_cast<void *const *>(vtable)[16]);
        const uint8_t ok = ((uint8_t(CC_THISCALL *)(void *, int32_t, int32_t, int32_t, uint32_t, uint32_t))fn)(
            reinterpret_cast<void *>(static_cast<uintptr_t>(object)), x - dx, y - dy, count, begin, 0x5Fu);
        if (ok == 0u) {
            return LevellingRating::Blocked;
        }

        /* 0x427828..0x42785B: the first word of the list (the count from 0x420470 is taken again) */
        const int32_t count2 = static_cast<int32_t>(S4R_VectorCount420470(const_cast<BuildingMaskList *>(list)));
        counter = 1u;
        word = count2 != 0 ? Peek32(list->begin) : 0u;

        if (cls == 3) {
            /* 0x427871..0x427949: the scan of the first list with the flag table (ebp) and the blocking tables 0x681E20 */
            const uint32_t flagsBase = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(game::map::Landscape::Get().CellFlags()));
            for (;;) {
                if (word == 0u) {
                    /* 0x427881..0x4278B6: the next word of the list */
                    bool exhausted = false;
                    for (;;) {
                        const uint32_t beginNow = list->begin;
                        if (beginNow == 0u) {
                            exhausted = true;
                            break;
                        }
                        const int32_t cnt = static_cast<int32_t>(list->end - beginNow) >> 2;
                        if (counter >= static_cast<uint32_t>(cnt)) {
                            exhausted = true;
                            break;
                        }
                        ++row;
                        bitIdx = start;
                        ++counter;
                        word = Peek32(beginNow + 4u * (counter - 1u));
                        if (word != 0u) {
                            break;
                        }
                    }
                    if (exhausted) {
                        skipAcc = true;
                        break;
                    }
                }
                /* 0x4278B8..0x4278FA: the bit of the word, its cell, the owner and the kind byte (+1) of the cell */
                while ((word & 0x80000000u) == 0u) {
                    word <<= 1;
                    ++bitIdx;
                }
                ++bitIdx;
                const uint32_t cellIdx = width * static_cast<uint32_t>(row) + static_cast<uint32_t>(bitIdx);
                word <<= 1;
                const uint16_t cellValue = game::map::Landscape::Get().TerritoryIndex()[cellIdx];
                if ((game::map::TileRecord::At(cellValue).OwningPlayer()) != static_cast<uint32_t>(ownerCheck)) {
                    return LevellingRating::Blocked;
                }
                const engine::CellKind kind = game::map::Landscape::Get().KindAt(cellIdx);
                if (kind != engine::CellKind::GrassStony) {
                    if (!engine::IsInGroup(kind, engine::CellKind::Rock)) {
                        return LevellingRating::Blocked;
                    }
                }
                if (kind == engine::CellKind::Rock) {
                    continue;
                }
                /* 0x42792B..0x427949: the six blocking entries of 0x681E20 must not have the bit 1 of the cell */
                for (uint32_t p = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(game::movement::WalkTables::NearOffsets())); p < EXE_ADDRESS(0x00681E38u); p += 4u) {
                    if ((Peek8(Peek32(p) + flagsBase + cellIdx) & 1u) != 0u) {
                        return LevellingRating::Blocked;
                    }
                }
            }
        } else {
            /* 0x42794E..0x427A39: the scan of the first list; the cell kinds (+1) are checked against the tag */
            for (;;) {
                if (word == 0u) {
                    /* 0x427952..0x42798B: the next word of the list */
                    bool exhausted = false;
                    for (;;) {
                        const uint32_t beginNow = list->begin;
                        if (beginNow == 0u) {
                            exhausted = true;
                            break;
                        }
                        const int32_t cnt = static_cast<int32_t>(list->end - beginNow) >> 2;
                        if (counter >= static_cast<uint32_t>(cnt)) {
                            exhausted = true;
                            break;
                        }
                        ++row;
                        bitIdx = start;
                        ++counter;
                        word = Peek32(beginNow + 4u * (counter - 1u));
                        if (word != 0u) {
                            break;
                        }
                    }
                    if (exhausted) {
                        break;
                    }
                }
                /* 0x42798D..0x427A2F */
                while ((word & 0x80000000u) == 0u) {
                    word <<= 1;
                    ++bitIdx;
                }
                ++bitIdx;
                const uint32_t cellIdx = width * static_cast<uint32_t>(row) + static_cast<uint32_t>(bitIdx);
                word <<= 1;
                const uint16_t cellValue = game::map::Landscape::Get().TerritoryIndex()[cellIdx];
                if ((game::map::TileRecord::At(cellValue).OwningPlayer()) != static_cast<uint32_t>(ownerCheck)) {
                    return LevellingRating::Blocked;
                }
                const engine::CellKind kind = game::map::Landscape::Get().KindAt(cellIdx);
                if (kind == engine::CellKind::GrassDark) {
                    return LevellingRating::Blocked;
                }
                if (engine::IsInGroup(kind, engine::CellKind::Beach)) {
                    for (uint32_t p = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(game::movement::WalkTables::NearOffsets())); p < EXE_ADDRESS(0x00681E38u); p += 4u) {
                        if ((Peek8(Peek32(p) + static_cast<uint32_t>(reinterpret_cast<uintptr_t>(game::map::Landscape::Get().CellFlags())) + cellIdx) & 0x5Fu) != 0u) {
                            return LevellingRating::Blocked;
                        }
                    }
                }
                const uint32_t bit = static_cast<uint32_t>(kind) >> 4;
                if ((tag & (1u << (bit & 31u))) == 0u) {
                    return LevellingRating::Blocked;
                }
            }
        }
    }

    /* 0x427A3A: a class 3 result takes the value 1; the second list (+0x2E4, +0x2E8) is summed */
    if (!skipAcc && cls == 3) {
        skipAcc = true;
    }
    if (!skipAcc) {
        /* 0x427A45..0x427B03: the bit scan of the second list; acc sums the kind bytes (+0) of the cells taken */
        const uint32_t begin2 = footprint->heightMask.begin;
        int32_t col = start;
        row = y - dy;                  /* 0x427A4D: the row of the second list starts again at y - dy */
        word = 0u;
        if (begin2 != 0u) {
            const int32_t cnt2 = static_cast<int32_t>(footprint->heightMask.end - begin2) >> 2;
            if (cnt2 != 0) {
                word = Peek32(begin2);
            }
        }
        uint32_t wordIndex = 1u;
        counter = 0u;
        acc = 0;
        for (;;) {
            if (word == 0u) {
                /* 0x427A90..0x427AB9: the next word of the second list */
                if (begin2 == 0u) {
                    break;
                }
                const int32_t cnt2 = static_cast<int32_t>(footprint->heightMask.end - begin2) >> 2;
                if (wordIndex >= static_cast<uint32_t>(cnt2)) {
                    break;
                }
                ++row;
                col = start;
                ++wordIndex;
                word = Peek32(begin2 + 4u * (wordIndex - 1u));
                continue;
            }
            /* 0x427ABB..0x427B03: the bit of the word and its cell, the kind byte (+0) added to acc */
            while ((word & 0x80000000u) == 0u) {
                word <<= 1;
                ++col;
            }
            ++col;
            word <<= 1;
            ++counter;
            const uint32_t cellIdx = width * static_cast<uint32_t>(row) + static_cast<uint32_t>(col);
            acc += static_cast<int32_t>(game::map::Landscape::Get().Bytes()[4u * cellIdx]);
        }

        /* 0x427B05..0x427B4C: the height error of the site (0x426D90, thiscall, x, y, player, ownerCheck, kind, quotient) */
        if (static_cast<int32_t>(counter) > 0) {
            const int32_t num = acc + (static_cast<int32_t>(counter) >> 1);
            const int32_t quotient = num / static_cast<int32_t>(counter);
            acc = static_cast<int32_t>(S4R_CBuildingLists_SiteHeightError426D90(this, x, y, player, ownerCheck, kind, quotient));
        }
    } else {
        /* 0x427B41: the value 1 */
        acc = 1;
    }

    /* 0x427B50..0x427B54 */
    if (acc == 0) {
        return LevellingRating::None;
    }
    if (mode != 1) {
        return RatingOfHeightError(static_cast<uint32_t>(acc));
    }

    /* 0x427B59..0x427BC4: the site index k: 0 for class 3, else the first free site of the player (0x427B88..0x427BB8) */
    uint32_t k = 0u;
    if (cls != 3) {
        const BuildingSiteGrid *const sitesOfPlayer = siteGrids[player];
        while (k < 30u && sitesOfPlayer[k].used != 0u) {
            ++k;
        }
        if (k == 30u) {
            return LevellingRating::None;
        }
    }

    /* 0x427BCC..0x427BE7: the placement (0x424750: thiscall, x, y, player, kind, 1) */
    const uint32_t placed = PlaceBuilding424750(x, y, player, kind, 1);
    if (placed == 0u) {
        return LevellingRating::None;
    }
    if (cls == 3) {
        return RatingOfHeightError(static_cast<uint32_t>(acc));
    }
    /* not in the original (the cheat "!tugurium"): the ground is levelled here, so the site gets no diggers */
    if (game::cheats::ChatCheats::BuildsInstantly()) {
        LevelSiteAtOnce(x, y);
        return RatingOfHeightError(static_cast<uint32_t>(acc));
    }
    if (acc == 1) {
        return LevellingRating::Least;
    }

    /* 0x427BF9..0x427C09: the new building's sub-object (+0x58) gets the call of 0x42B2A0 (thiscall, k, acc; ret 8) */
    void *const sub = static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[placed])->role;
    reinterpret_cast<game::roles::buildings::CBuildingSiteRole *>(sub)->SetSiteSlotAndSize(static_cast<int32_t>(k), acc);

    /* 0x427C0E..0x427CFE: the site's record and its grid; the grid (31 by 31 cells from x - 15, y - 15) takes the scratch
       heights (+0x467DB) into the kind table and the marks; the heights from the kind table give sub+0x17C */
    BuildingSiteGrid &site = siteGrids[player][k];
    site.used = 1u;
    uint8_t *const marks0 = &site.targetHeight[0][0];
    const uint8_t *const heights0 = &scratchHeights[0][0];
    for (int32_t i = 0; i < 31; ++i) {
        const int32_t rowIndex = y + i - 15;
        int32_t colIndex = x - 15;
        const uint8_t *h = heights0 + i;
        uint8_t *m = marks0 + i;
        do {
            const uint32_t cellIdx = static_cast<uint32_t>(game::map::Landscape::Get().Size()) * static_cast<uint32_t>(rowIndex) + static_cast<uint32_t>(colIndex);
            const uint8_t kb = game::map::Landscape::Get().Bytes()[4u * cellIdx];
            const uint8_t hv = *h;
            if (kb != hv) {
                const uint32_t flags = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(game::map::Landscape::Get().CellFlags()));
                Poke8(flags + cellIdx, static_cast<uint8_t>(Peek8(flags + cellIdx) | 0x10u));
                *m = hv;
                if (hv != 0u) {
                    const int32_t diff = static_cast<int32_t>(kb) - static_cast<int32_t>(hv);
                    const uint32_t counter17C = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(sub)) + 0x17Cu;
                    if (diff > 0) {
                        Poke32(counter17C, Peek32(counter17C) + static_cast<uint32_t>(diff));
                    } else {
                        Poke32(counter17C, Peek32(counter17C) - static_cast<uint32_t>(diff));
                    }
                }
            } else {
                *m = 0u;
            }
            ++colIndex;
            h += 32u;
            m += 32u;
        } while (15 - x + colIndex < 31);
    }
    return RatingOfHeightError(static_cast<uint32_t>(acc));
}

/* 0x427610 (thiscall, five stack arguments; ret 0x14) */
int32_t CC_THISCALL S4R_CBuildingLists_FindSite427610(CBuildingLists *self, int x, int y, int player, int kind, int mode)
{
    const int32_t r = static_cast<int32_t>(self->FindSite427610(x, y, player, kind, mode));
    /* not a tail call: a jump at the end would hide this function's ret 0x14 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x424750 (thiscall, five stack arguments x, y, player, kind, flag; ret 0x14). Places one building of the given kind for the
   player. Returns 0 when the building count reached 4000, after a kind 0x50 placement that found a first object, and otherwise
   the new building's object id. The stack-frame cleanups of the original (the role's destructor and the block free, run by the
   handler at 0x5B2693) are not modelled: exceptions from the calls below propagate without them. The pending role move (0x428C70)
   is written out inline: the byte moves out of the source and the pointer is copied.
   The unported callees are called at their original addresses. */
uint32_t CBuildingLists::PlaceBuilding424750(int x, int y, int player, int kind, int flag)
{
    if (buildingCount >= 0xFA0) {
        return 0;
    }
    bool okFlag = false;
    if (kind == 0x50) {
        if (FirstObject(player, 0x50) != 0) {
            okFlag = true;
        }
        const uint32_t packed = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
        /* 0x428B90: thiscall, two stack arguments (packed position, player); returns a byte */
        const uint8_t placed = AddManakopterHall(packed, player);
        if (placed == 0u) {
            BBSupportTracePrintF(1, "Couldn't build ManakopterHall at pos %d,%d for player %d", x, y, player);
        }
    }
    ++buildingCount;

    /* 0x424AF0: cdecl, three arguments (kind, the player's word of 0x7D19B4, flag); the result is the pending role */
    const uint32_t roleResult = S4R_CreateBuildingRole424AF0(
        kind, static_cast<uint32_t>(game::CPlayerManager::Info(player).race), flag);
    uint8_t pendingByte = roleResult != 0u ? 1u : 0u;
    void *pendingPtr = reinterpret_cast<void *>(roleResult);

    const int id = S4R_CObjectList_AllocId();
    void *const block = S4R_CBuildingLists_AllocBlock(0x68);

    game::simulation::CBuilding *obj = nullptr;
    if (block != nullptr) {
        /* 0x428C70: move the pending role into the temporary: the byte is copied and the source byte cleared */
        const uint8_t movedByte = pendingByte;
        pendingByte = 0u;
        void *const movedPtr = pendingPtr;
        obj = static_cast<game::simulation::CBuilding *>(block)->Construct(x, y, kind, player, movedByte, static_cast<game::roles::IBuildingRole *>(movedPtr), id);
    }

    /* a null block (out of memory) faults here, as the original does */
    const uint16_t kindWord = obj->type;
    int32_t owned = 0;
    if (flag == 0) {
        owned = 1;
        /* 0x41F570: thiscall, no arguments, on the new object */
        obj->MarkFootprint();
        /* 0x4B92C0: thiscall on the object at 0x795938, three arguments (player, kind word, 1) */
        S4R_Add4B92C0(&game::statistics::CStatistic::Instance(), player, static_cast<int32_t>(kindWord), 1);
        obj->AddFlag(ObjectFlags::Bit16);
    }
    PushFront(player, static_cast<int32_t>(kindWord), static_cast<uint32_t>(id));
    /* not in the original (the cheat "!tugurium"): the new site needs no construction */
    if (flag == 1 && game::cheats::ChatCheats::BuildsInstantly()) {
        reinterpret_cast<game::roles::buildings::CBuildingSiteRole *>(obj->role)->SkipConstruction();
    }

    /* 0x426250: thiscall, four arguments (player, kind word, owned, 1) */
    AddToCounter(player, static_cast<int32_t>(kindWord), owned, 1);
    if (okFlag) {
        const int32_t savedHallTime = manakopterHallTime[player];
        /* 0x425D50: thiscall, three arguments (x, y, player) */
        FindManakopterSite(x, y, player);
        manakopterHallTime[player] = savedHallTime;
        /* the pending role was moved above, so the original's release of it (the vtable call) does not run */
        return 0;
    }
    /* the original returns ebx, which 0x424897 reloads with the object id (the caller indexes the object table with it) */
    return static_cast<uint32_t>(id);
}

/* not in the original (the cheat "!tugurium") */
void CBuildingLists::LevelSiteAtOnce(int x, int y)
{
    const int32_t width = game::map::Landscape::Get().Size();
    uint8_t *const map = game::map::Landscape::Get().Bytes();
    engine::IGfxEngine *const gfx = engine::IGfxEngine::Current();
    for (int32_t i = 0; i <= 30; ++i) {
        for (int32_t j = 0; j <= 30; ++j) {
            const int32_t column = x - 15 + i;
            const int32_t row = y - 15 + j;
            const uint8_t wanted = scratchHeights[i][j];
            if (wanted == 0 || wanted == map[(width * row + column) * 4]) {
                continue;
            }
            map[(width * row + column) * 4] = wanted;
            gfx->UpdateWorldPosition(column, row);
        }
    }
}

/* 0x424750 (thiscall, five stack arguments; ret 0x14) */
uint32_t CC_THISCALL S4R_CBuildingLists_PlaceBuilding424750(game::buildings::CBuildingLists *self, int x, int y, int player, int kind, int flag)
{
    const uint32_t r = self->PlaceBuilding424750(x, y, player, kind, flag);
    /* not a tail call: a jump at the end would hide this function's ret 0x14 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
/* 0x428B90 (thiscall, two stack arguments: packed position, player; ret 8; returns a byte). A player holds at most 20
   manakopter hall positions: a full list traces and returns 0; otherwise the position is stored at the end of the player's
   block of 20 and the count is raised. The block of player p starts at manakopterHalls + 20*p elements (4 bytes each). */
uint8_t CBuildingLists::AddManakopterHall(uint32_t packed, int player)
{
    const int32_t count = manakopterHallCount[player];
    if (count == 20) {
        BBSupportTracePrintF(2, "Too many ManakopterHallPositions. Player %d", player);
        return 0;
    }
    *reinterpret_cast<uint32_t *>(&manakopterHalls[player][count]) = packed;
    manakopterHallCount[player] = count + 1;
    return 1;
}

/* 0x428B90 (thiscall, two stack arguments; ret 8) */
uint8_t CC_THISCALL S4R_CBuildingLists_AddManakopterHall428B90(game::buildings::CBuildingLists *self, uint32_t packed, int player)
{
    const uint8_t r = self->AddManakopterHall(packed, player);
    /* not a tail call: a jump at the end would hide this function's ret 8 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
/* 0x428AE0 (thiscall, one stack argument; ret 4) */
uint32_t CC_THISCALL S4R_CBuildingLists_FindManakopterHallSite(game::buildings::CBuildingLists *self, uint32_t player)
{
    const uint32_t r = self->FindManakopterHallSite(player);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x426250 (thiscall, four stack arguments: player, kind, owned flag, delta; ret 0x10). The counters of the slot
   kind + 83*player (8 bytes each): the owned flag 1 adds to BuildingCount::finished, 0 to underConstruction;
   any other flag writes nothing. */
void CBuildingLists::AddToCounter(int player, int kind, uint32_t owned, int32_t delta)
{
    if (owned > 1u) {
        return;
    }
    const uint32_t slot = static_cast<uint32_t>(kind + 83 * player);
    BuildingCount &entry = (&counts[0][0])[slot];
    int32_t &counter = owned == 1u ? entry.finished : entry.underConstruction;
    counter += delta;
}

/* 0x426250 (thiscall, four stack arguments; ret 0x10) */
void CC_THISCALL S4R_CBuildingLists_AddToCounter426250(game::buildings::CBuildingLists *self, int player, int kind, uint32_t owned, int32_t delta)
{
    self->AddToCounter(player, kind, owned, delta);
    /* not a tail call: a jump at the end would hide this function's ret 0x10 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
/* 0x4282D0 (thiscall, two stack arguments: the building id and the new player; ret 8). See the header. The object is read without
   a null check, as in the original: a non-building id (kind byte +0x0A not 8) gives a null object, and the read of its +0x20 crashes
   in both. The original reads the type word (+0xC) and the owner nibble (+0x20) before any call, then compares the owner with the
   new player (equal: nothing more). The nibble is read again after the TakeOut and RemoveOfKind calls, as the original does. */
void CBuildingLists::ChangeOwner(uint32_t id, int32_t player)
{
    game::simulation::ObjectBase *const found = game::simulation::CObjectList::Instance()[id];
    game::simulation::ObjectBase *const building = (found != nullptr && static_cast<uint8_t>(found->kind) == 8) ? found : nullptr;
    const int32_t kind = static_cast<int32_t>(building->type);
    const int32_t oldPlayer = static_cast<int32_t>(building->Player());
    if (oldPlayer == player)
        return;
    AddToCounter(oldPlayer, kind, 1, -1);
    TakeOut(oldPlayer, kind, id);
    game::statistics::CStatistic::Instance().RemoveOfKind(oldPlayer, kind, 1);
    building->SetPlayer(static_cast<unsigned>(player));
    PushFront(player, kind, id);
    AddToCounter(player, kind, 1, 1);
    /* 0x4B92C0 on the statistic at 0x795938: (new player, kind, 1); its eax is not kept here (see the header) */
    S4R_Add4B92C0(&game::statistics::CStatistic::Instance(), player, kind, 1);
}

/* 0x4B92C0 (thiscall on the object at 0x795938; three stack arguments: player, kind, value; ret 0xC). Adds value to the
   dword at +0x22C of slot kind + 1098*player and to the dword at +0x610 of slot 549*player (8-byte stride), then calls the
   CStatistic::AddWeightedAmount (0x4B9FC0, thiscall, four arguments: player, the player's word of 0x7D19B4 at 48*player, kind, value) and returns its eax. */
uint32_t CC_THISCALL S4R_Add4B92C0(void *self, int32_t player, int32_t kind, int32_t value)
{
    game::statistics::StatisticKindBlock *const blocks = static_cast<game::statistics::StatisticKindBlock *>(self);
    blocks[player].byKind[kind] += value;
    blocks[player].total610 += value;
    const uint32_t table = static_cast<uint32_t>(game::CPlayerManager::Info(player).race);
    const uint32_t r = static_cast<game::statistics::CStatistic *>(self)->AddWeightedAmount(static_cast<uint32_t>(player), table, static_cast<uint32_t>(kind), value);
    /* not a tail call: the original's eax is returned after the call */
    S4R_NO_TAIL_JUMP();
    return r;
}
/* 0x424AF0 (cdecl; three args: index, group, flag; ret 0). The building role factory: when the low byte of flag is 1 it
   allocates a 0x1C8-byte site role and constructs it through 0x42A800 (the hooked CBuildingSiteRole::Construct), returning
   that call's eax. Otherwise the role byte of the record at 0x68CFB0 + 848*(index + 83*group) selects one of the 21 classes:
   each allocates its object, runs its constructor (0x428D10 or one of the class constructors), writes its fields and its
   vtable, and returns the object. The byte written as B is the high byte of the new pointer: the original stores the
   pointer over the flag slot before it reads that byte. Unknown roles report and trap, as the original does with int3.
   The SEH frame of the original is not modelled. */
namespace {

uint8_t *NewRoleObject424AF0(uint32_t size)
{
    return static_cast<uint8_t *>(msvc6::OperatorNew(size));
}

void Ctor424AF0(uint8_t *obj, uint32_t address)
{
    ((void(CC_THISCALL *)(void *))address)(obj);
}

uint32_t CtorReturn424AF0(uint8_t *obj, uint32_t address)
{
    return ((uint32_t(CC_THISCALL *)(void *))address)(obj);
}

void PutDword424AF0(uint8_t *obj, uint32_t offset, uint32_t value)
{
    *reinterpret_cast<uint32_t *>(obj + offset) = value;
}

void PutByte424AF0(uint8_t *obj, uint32_t offset, uint8_t value)
{
    *reinterpret_cast<uint8_t *>(obj + offset) = value;
}

uint8_t HighByte424AF0(const uint8_t *obj)
{
    return static_cast<uint8_t>(reinterpret_cast<uintptr_t>(obj) >> 24);
}

/* the object's vtable and its fields after the constructor: the vtable at +0, then the fields listed in the case */
uint8_t *Case424AF0(uint32_t size, uint32_t constructor, uint32_t vtable, uint32_t caseKind, uint8_t *&obj)
{
    obj = NewRoleObject424AF0(size);
    if (obj == nullptr) {
        return nullptr;
    }
    Ctor424AF0(obj, constructor);
    PutDword424AF0(obj, 0, vtable);
    (void)caseKind;
    return obj;
}

} // namespace

uint32_t CC_CDECL S4R_CreateBuildingRole424AF0(int32_t index, uint32_t group, uint32_t flag)
{
    if (static_cast<uint8_t>(flag) == 1u) {
        uint8_t *const site = NewRoleObject424AF0(0x1C8);
        if (site == nullptr) {
            return 0;
        }
        return CtorReturn424AF0(site, EXE_ADDRESS(0x0042A800u));
    }
    const BuildingFootprint *const record = &BuildingFootprint::At(static_cast<uint32_t>(index) + 83u * group);
    const uint32_t k = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(record->kind))) - 1u;
    if (k > 20u) {
        /* the original reports the role with BBSupportDbgReportF and traps with int3 when the report returns 0 */
        const char *name = CBuildingLists::KindName(static_cast<uint32_t>(index));
        if (name == nullptr) {
            name = "Unknown";
        }
        const int report = BBSupportDbgReportF(
            0,reinterpret_cast<const char *>(EXE_ADDRESS(0x006287B8u)), 0x32Cu, reinterpret_cast<const char *>(EXE_ADDRESS(0x00628808u)),
            static_cast<int>(index), name, static_cast<int>(group));
        if (report == 0) {
            __asm__ volatile("int3");
        }
        return 0;
    }

    uint8_t *obj = nullptr;
    switch (k) {
    case 0: // 0x180, 428D10, vtable 5C4EB4
        obj = Case424AF0(0x180, EXE_ADDRESS(0x00428D10u), EXE_ADDRESS(0x005C4EB4u), 0, obj);
        return obj == nullptr ? 0u : reinterpret_cast<uintptr_t>(obj);
    case 1: { // 0x190
        obj = Case424AF0(0x190, EXE_ADDRESS(0x00428D10u), EXE_ADDRESS(0x005C4E30u), 1, obj);
        if (obj == nullptr) return 0;
        game::roles::buildings::CWorkUpBuildingRole *const role1 = reinterpret_cast<game::roles::buildings::CWorkUpBuildingRole *>(obj);
        role1->idsAllocator = HighByte424AF0(obj);
        role1->idsBegin = nullptr;
        role1->idsEnd = nullptr;
        role1->idsCap = 0;
        return reinterpret_cast<uintptr_t>(obj);
    }
    case 2: { // 0x194
        obj = Case424AF0(0x194, EXE_ADDRESS(0x00428D10u), EXE_ADDRESS(0x005C41C0u), 2, obj);
        if (obj == nullptr) return 0;
        game::roles::buildings::CAnimalRanchRole *const role2 = reinterpret_cast<game::roles::buildings::CAnimalRanchRole *>(obj);
        role2->mode = HighByte424AF0(obj);
        role2->buffer = nullptr;
        role2->field188 = 0;
        role2->field18C = 0;
        return reinterpret_cast<uintptr_t>(obj);
    }
    case 3: { // 0x1B0
        obj = Case424AF0(0x1B0, EXE_ADDRESS(0x00428D10u), EXE_ADDRESS(0x005C4DACu), 3, obj);
        if (obj == nullptr) return 0;
        game::roles::buildings::CProductionBuildingRole *const role3 = reinterpret_cast<game::roles::buildings::CProductionBuildingRole *>(obj);
        role3->byte180 = HighByte424AF0(obj);
        role3->listA = nullptr;
        role3->listAEnd = nullptr;
        role3->listACap = nullptr;
        role3->byte190 = HighByte424AF0(obj);
        role3->listB = nullptr;
        role3->listBEnd = nullptr;
        role3->listBCap = nullptr;
        role3->byte1A0 = HighByte424AF0(obj);
        role3->listC = nullptr;
        role3->listCEnd = nullptr;
        role3->listCCap = nullptr;
        return reinterpret_cast<uintptr_t>(obj);
    }
    case 4: // 0x19C; 4428D0 writes its own vtable and returns the object in eax
        obj = NewRoleObject424AF0(0x19C);
        if (obj == nullptr) return 0;
        return CtorReturn424AF0(obj, EXE_ADDRESS(0x004428D0u));
    case 5: // 0x180, 428D10, vtable 5C4D28
        obj = Case424AF0(0x180, EXE_ADDRESS(0x00428D10u), EXE_ADDRESS(0x005C4D28u), 5, obj);
        return obj == nullptr ? 0u : reinterpret_cast<uintptr_t>(obj);
    case 6: // 0x1BC; 4349F0 returns the object
        obj = NewRoleObject424AF0(0x1BC);
        if (obj == nullptr) return 0;
        return CtorReturn424AF0(obj, EXE_ADDRESS(0x004349F0u));
    case 7: // 0x180, vtable 5C4CA4
        obj = Case424AF0(0x180, EXE_ADDRESS(0x00428D10u), EXE_ADDRESS(0x005C4CA4u), 7, obj);
        return obj == nullptr ? 0u : reinterpret_cast<uintptr_t>(obj);
    case 8: // 0x180, vtable 5C4C20
        obj = Case424AF0(0x180, EXE_ADDRESS(0x00428D10u), EXE_ADDRESS(0x005C4C20u), 8, obj);
        return obj == nullptr ? 0u : reinterpret_cast<uintptr_t>(obj);
    case 9: { // 0x1B8
        obj = Case424AF0(0x1B8, EXE_ADDRESS(0x00428D10u), EXE_ADDRESS(0x005C4B9Cu), 9, obj);
        if (obj == nullptr) return 0;
        game::roles::buildings::CMilitaryBuildingRole *const role9 = reinterpret_cast<game::roles::buildings::CMilitaryBuildingRole *>(obj);
        role9->ctorFlag = HighByte424AF0(obj);
        role9->buffer19C = nullptr;
        role9->buffer19CEnd = 0;
        role9->buffer19CCap = 0;
        role9->ctorFlag2 = HighByte424AF0(obj);
        role9->idsBegin = nullptr;
        role9->idsEnd = nullptr;
        role9->idsCap = nullptr;
        return reinterpret_cast<uintptr_t>(obj);
    }
    case 10: // 0x190; 41D640 returns the object
        obj = NewRoleObject424AF0(0x190);
        if (obj == nullptr) return 0;
        return reinterpret_cast<uintptr_t>(reinterpret_cast<game::roles::buildings::CBarrackRole *>(obj)->ConstructDefault());
    case 11: // 0x1BC; 439D00 returns the object
        obj = NewRoleObject424AF0(0x1BC);
        if (obj == nullptr) return 0;
        return CtorReturn424AF0(obj, EXE_ADDRESS(0x00439D00u));
    case 12: // 0x2B4; 43B240 returns the object
        obj = NewRoleObject424AF0(0x2B4);
        if (obj == nullptr) return 0;
        return CtorReturn424AF0(obj, EXE_ADDRESS(0x0043B240u));
    case 13: // 0x180, vtable 5C4B18
        obj = Case424AF0(0x180, EXE_ADDRESS(0x00428D10u), EXE_ADDRESS(0x005C4B18u), 13, obj);
        return obj == nullptr ? 0u : reinterpret_cast<uintptr_t>(obj);
    case 14: { // 0x1C0
        obj = Case424AF0(0x1C0, EXE_ADDRESS(0x00428D10u), EXE_ADDRESS(0x005C4A94u), 14, obj);
        if (obj == nullptr) return 0;
        game::roles::buildings::CCastleRole *const role14 = reinterpret_cast<game::roles::buildings::CCastleRole *>(obj);
        role14->ctorFlag = HighByte424AF0(obj);
        role14->buffer19C = nullptr;
        role14->field1A0 = 0;
        role14->field1A4 = 0;
        role14->ctorFlag2 = HighByte424AF0(obj);
        role14->idsBegin = nullptr;
        role14->idsEnd = nullptr;
        role14->idsCap = nullptr;
        return reinterpret_cast<uintptr_t>(obj);
    }
    case 15: // 0x184, vtable 5C4A10
        obj = Case424AF0(0x184, EXE_ADDRESS(0x00428D10u), EXE_ADDRESS(0x005C4A10u), 15, obj);
        return obj == nullptr ? 0u : reinterpret_cast<uintptr_t>(obj);
    case 16: { // 0x180, vtable 5C44F4; the byte at +0x17C is cleared
        obj = Case424AF0(0x180, EXE_ADDRESS(0x00428D10u), EXE_ADDRESS(0x005C44F4u), 16, obj);
        if (obj == nullptr) return 0;
        game::roles::buildings::CBigTempleRole *const role16 = reinterpret_cast<game::roles::buildings::CBigTempleRole *>(obj);
        role16->orders17C = 0;
        return reinterpret_cast<uintptr_t>(obj);
    }
    case 17: // 0x1B4; 42E7D0 returns the object
        obj = NewRoleObject424AF0(0x1B4);
        if (obj == nullptr) return 0;
        return reinterpret_cast<uintptr_t>(S4R_CDarkTempleRole_Construct(reinterpret_cast<game::roles::buildings::CDarkTempleRole *>(obj)));
    case 18: // 0x17C, vtable 5C498C
        obj = Case424AF0(0x17C, EXE_ADDRESS(0x00428D10u), EXE_ADDRESS(0x005C498Cu), 18, obj);
        return obj == nullptr ? 0u : reinterpret_cast<uintptr_t>(obj);
    case 19: // 0x19C, vtable 5C4908
        obj = Case424AF0(0x19C, EXE_ADDRESS(0x00428D10u), EXE_ADDRESS(0x005C4908u), 19, obj);
        return obj == nullptr ? 0u : reinterpret_cast<uintptr_t>(obj);
    default: // 20: 0x198; 431460 returns the object
        obj = NewRoleObject424AF0(0x198);
        if (obj == nullptr) return 0;
        return CtorReturn424AF0(obj, EXE_ADDRESS(0x00431460u));
    }
}

/* 0x424AF0 (cdecl; three args; ret 0) */
uint32_t CC_CDECL S4R_CBuildingLists_CreateRole424AF0(int32_t index, uint32_t group, uint32_t flag)
{
    const uint32_t r = S4R_CreateBuildingRole424AF0(index, group, flag);
    /* not a tail call: the result of the factory is returned after the call */
    S4R_NO_TAIL_JUMP();
    return r;
}
/* 0x428D10 (thiscall, no stack args; ret 0): the base constructor of the building role classes. Sets the vtable at +0, clears
   the small fields at +4..+0x1D, +0x16D and +0x178, clears the ten dword pairs at +0x4C and +0x50 (stride 8), calls 0x429A30
   on the object (the hooked RoleClearFields port, 0x429A30), then clears +0x164 and +0x20, and returns the object. */
uint32_t CC_THISCALL S4R_RoleBaseConstruct428D10(void *self)
{
    uint8_t *const obj = static_cast<uint8_t *>(self);
    game::roles::IBuildingRole *const role = static_cast<game::roles::IBuildingRole *>(self);
    role->active = 0;
    role->flag05 = 0;
    role->ownerId = 0;
    role->targetId = 0;
    role->ticks = 0;
    role->candidateValue = 0;
    role->candidatePosition = 0;
    role->hasTarget = 0;
    role->nextLimit = 0;
    static_cast<game::roles::TypedBuildingRole *>(role)->typeRecord = nullptr;
    role->vtable = reinterpret_cast<void *>(EXE_ADDRESS(0x005C4244u));
    for (uint32_t k = 0; k < 10u; ++k) {
        role->jobs[k].job = 0;
        role->jobs[k].counter = 0;
    }
    /* 0x429A30: RoleClearFields, the hooked port, reached at the same address */
    S4R_RoleClearFields429A30(obj);
    role->level = 0;
    role->candidateCallback = 0;
    /* not a tail call: the object is returned in eax after the call */
    S4R_NO_TAIL_JUMP();
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(obj));
}
/* 0x429A30 (thiscall, no stack args; ret 0): straight-line; clears the words at +0x14, +0x16, +0x18, +0x1A and the byte at +0x1C. */
void CC_THISCALL S4R_RoleClearFields429A30(void *self)
{
    uint8_t *const obj = static_cast<uint8_t *>(self);
    game::roles::IBuildingRole *const role = static_cast<game::roles::IBuildingRole *>(self);
    role->searchCursor0 = 0;
    role->searchLimit0 = 0;
    role->searchCursor1 = 0;
    role->searchLimit1 = 0;
    role->searchWrapPending = 0;
    S4R_NO_TAIL_JUMP();
}
namespace {

/* the spiral of candidate cells of 0x425D50: a signed (dx, dy) byte pair at p-1 and p for every 4 bytes from p = 0x66E6ED
   up to 0x67819D (9900 entries; the table is static data of the executable) */
const uintptr_t kHallCandidatesBegin425D50 = EXE_ADDRESS(0x0066E6EDu);
const uintptr_t kHallCandidatesEnd425D50   = EXE_ADDRESS(0x0067819Du);

/* the object with this id (CObjectList), or null */
game::simulation::CBuilding *ObjectById425D50(uint32_t id)
{
    return static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id]);
}

/* the vector object at vec (begin +4, end +8): true when the word of row y - row0 has the bit of column x - 1 set. The walk
   of the original starts at column base (bit 31) and moves one column per bit, so that column is bit 31 - (x - 1 - base). */
bool HallBitSet425D50(const uint8_t *vec, int32_t base, int32_t row0, int32_t x, int32_t y)
{
    const uint32_t begin = *reinterpret_cast<const uint32_t *>(vec + 4);
    const uint32_t end   = *reinterpret_cast<const uint32_t *>(vec + 8);
    const uint32_t count = begin == 0u ? 0u : (end - begin) >> 2;
    const int32_t  column = x - 1 - base;
    if (column < 0 || column > 31) {
        return false;
    }
    const int64_t row = static_cast<int64_t>(y) - static_cast<int64_t>(row0);
    if (row < 0 || row >= static_cast<int64_t>(count)) {
        return false;
    }
    const uint32_t word = *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(begin) + 4u * static_cast<uint32_t>(row));
    return ((word >> (31 - column)) & 1u) != 0u;
}

/* the callee 0x41FBA0 (CBuilding::RemoveFromMap, thiscall on the object, one stack argument, ret 4): its eax (the role's slot 11
   result) is what FindManakopterSite returns on this path */
uint32_t CallHallSite425D50(game::simulation::CBuilding *record, int32_t arg)
{
    return record->RemoveFromMap(static_cast<uint8_t>(arg));
}

} // namespace

/* 0x425D50 (thiscall on the object; three stack arguments x, y, player; ret 0xC). Searches the spiral of candidate cells
   around (x, y). A candidate is an object of type 8 in one of the two cell maps (G1 at 0x681E08, G2 at 0x6829A4) whose
   footprint, taken from the type record of its kind and owner, has a bit set at (x, y) in one of its two vectors. A hall
   (word +0xC == 0x50) found this way stores the active object's +0x20 value (or 0) in manakopterHallTime for its player
   nibble. The return value is the player for the early exits and the callee result otherwise; the loop-exhausted exit
   returns 0 (the original leaves eax as it was, and the caller CBuildingLists.cpp ignores the value). */
uint32_t CBuildingLists::FindManakopterSite(int x, int y, int player)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint32_t ux = static_cast<uint32_t>(x);
    const uint32_t uy = static_cast<uint32_t>(y);
    if (ux >= width || uy >= width) {
        return static_cast<uint32_t>(y);
    }
    const uint32_t centre = uy * width + ux;
    if (!engine::IsLandKind(game::map::Landscape::Get().KindAt(centre))) {
        return static_cast<uint32_t>(y);
    }
    const uint16_t *map1 = game::map::Landscape::Get().CellWords();
    const uint16_t *map2 = game::map::Landscape::Get().ObjectStore();

    for (uintptr_t p = kHallCandidatesBegin425D50; p < kHallCandidatesEnd425D50; p += 4) {
        const int32_t dx = static_cast<int8_t>(*reinterpret_cast<const uint8_t *>(p - 1));
        const int32_t dy = static_cast<int8_t>(*reinterpret_cast<const uint8_t *>(p));
        const uint32_t nx = static_cast<uint32_t>(x + dx);
        const uint32_t ny = static_cast<uint32_t>(y + dy);
        if (nx >= width || ny >= width) {
            continue;
        }
        const uint32_t cell = ny * width + nx;
        game::simulation::CBuilding *rec = ObjectById425D50(map1[cell]);
        if (rec == nullptr || rec->kind != game::simulation::ObjectKind::Building) {
            rec = ObjectById425D50(map2[cell]);
            if (rec == nullptr || rec->kind != game::simulation::ObjectKind::Building) {
                continue;
            }
        }
        if (rec->buildingKind == BuildingKind::Manacopterhall) {
            /* the original stores into this + 0x472D0 + 4 * (byte +0x20 >> 4) the active object's +0x20 value, or 0 */
            const uint32_t active = reinterpret_cast<uintptr_t>(game::states::game::CStateGame::Current());
            const uint32_t hallTime = active != 0u ? *reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(active) + 0x20u) : 0u;
            manakopterHallTime[rec->Player()] = static_cast<int32_t>(hallTime);
        }
        const game::RaceKind kind = rec->Race();
        const uint32_t typeIndex = 83u * static_cast<unsigned>(kind) + rec->buildingType;
        const BuildingFootprint *type = &BuildingFootprint::At(typeIndex);
        const int32_t ox = type->dx;
        const int32_t oy = type->dy;
        const uint32_t pos = static_cast<uint32_t>(static_cast<int>(rec->pos));
        const int32_t baseColumn = static_cast<int32_t>(pos & 0xFFFFu) - ox - 1;
        const int32_t row0 = (static_cast<int32_t>(pos) >> 16) - oy;

        bool hit = HallBitSet425D50(reinterpret_cast<const uint8_t *>(&type->siteMask), baseColumn, row0, x, y);
        if (!hit && type->isWaterKind != 0) {
            hit = HallBitSet425D50(reinterpret_cast<const uint8_t *>(&type->mask310), baseColumn, row0, x, y);
        }
        if (!hit) {
            continue;
        }
        const bool kindThree = kind == game::RaceKind::DarkTribe;
        if (player < -1) {
            return static_cast<uint32_t>(player);
        }
        if (player == 0 && kindThree) {
            return 0u;
        }
        if (player > 0 && kindThree) {
            return static_cast<uint32_t>(player);
        }
        return CallHallSite425D50(rec, player > 0 ? player : 0);
    }
    return 0u;
}

/* 0x425D50 (thiscall; three stack arguments; ret 0xC) */
uint32_t CC_THISCALL S4R_CBuildingLists_FindManakopterSite425D50(game::buildings::CBuildingLists *self, int x, int y, int player)
{
    const uint32_t r = self->FindManakopterSite(x, y, player);
    /* not a tail call: the result is returned after this function's own ret 0xC */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x428250 (thiscall, two stack arguments: the player and the limit; ret 8; the result is al). The original's eax keeps the upper bits
   of the limit on a true result (mov al, 1), so the result is built the same way; on a false result its eax is 0. The walk: for each of
   the five kinds of the table at 0x5C4890 (0x2E, 0x2F, 0x30, 0x32, 0x33) the list of (player, kind) from FirstObject goes on through
   nextInList (+0x2A, a word); an object with flag 0x2000000 whose role's byte +0x1D is nonzero is counted, and the result is true as
   soon as the count reaches the limit. A limit of 0 or less is true at once. The original has no exception frame and no null check. */
uint32_t CBuildingLists::ReachedFlaggedCount(int player, int limit)
{
    const uint32_t trueResult = (static_cast<uint32_t>(limit) & 0xFFFFFF00u) | 1u;
    if (limit <= 0) {
        return trueResult;
    }
    static constexpr int kFlaggedKinds[5] = {0x2E, 0x2F, 0x30, 0x32, 0x33};
    int count = 0;
    for (const int kind : kFlaggedKinds) {
        uint32_t id = static_cast<uint32_t>(FirstObject(player, kind));
        while (id != 0) {
            const game::simulation::CBuilding *const building = static_cast<const game::simulation::CBuilding *>(
                game::simulation::CObjectList::Instance()[id]);
            if (building->HasFlag(game::simulation::ObjectFlags::Bit25) && building->role->hasTarget != 0) {
                ++count;
                if (count >= limit) {
                    return trueResult;
                }
            }
            id = building->nextInList;
        }
    }
    return 0;
}

uint32_t CC_THISCALL S4R_CBuildingLists_ReachedFlaggedCount(game::buildings::CBuildingLists *self, int player, int limit)
{
    const uint32_t result = self->ReachedFlaggedCount(player, limit);
    /* not a tail call: keeps the ret 8 of this function visible to tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x428390 (thiscall, five stack arguments: player, kind, key, unflaggedCount, flaggedCount; ret 0x14; returns eax). See the header.
   Both counters are cleared before the first id is tested, as the original does. The cell of an object is y * width + x of its
   point4C, computed inline as the original does (0x420290 is the same formula). The original has no exception frame. */
uint32_t CBuildingLists::CountChainAtKey(int32_t player, int32_t kind, uint32_t key, uint32_t *unflaggedCount, uint32_t *flaggedCount)
{
    *unflaggedCount = 0;
    *flaggedCount = 0;
    uint32_t id = static_cast<uint32_t>(FirstObject(player, kind));
    while (id != 0) {
        game::simulation::ObjectBase *const obj =
            game::simulation::CObjectList::Instance()[id];
        if (obj == nullptr || static_cast<uint8_t>(obj->kind) != 8u) {
            return id; /* the original leaves the loop with eax = this id */
        }
        const auto *const building = static_cast<const game::simulation::CBuilding *>(obj);
        if (building->HasFlag(game::simulation::ObjectFlags::UnderConstruction | game::simulation::ObjectFlags::Bit25)) {
            const int32_t point = building->point4C;
            const int32_t width = game::map::Landscape::Get().Size();
            const int32_t cell = static_cast<int32_t>(static_cast<uint32_t>(point >> 16) * static_cast<uint32_t>(width) +
                                                      static_cast<uint32_t>(point & 0xFFFF));
            const uint16_t *const cellOwners = game::map::CTiling::TileIdGrid(0);
            const uint32_t owner = cellOwners[cell];
            const game::map::TileRecord &record = game::map::TileRecord::At(owner);
            if (record.EcoSectorIndex() == key) {
                if (building->HasFlag(game::simulation::ObjectFlags::Bit25)) {
                    ++*flaggedCount;
                } else {
                    ++*unflaggedCount;
                }
            }
        }
        id = building->nextInList;
    }
    return id; /* 0 at the end of the list */
}

/* 0x428390 (thiscall, five stack arguments; ret 0x14; returns eax): the hook entry of CountChainAtKey */
uint32_t CC_THISCALL S4R_CBuildingLists_CountChainAtKey428390(game::buildings::CBuildingLists *self, int32_t player, int32_t kind,
                                                               uint32_t key, uint32_t *unflaggedCount, uint32_t *flaggedCount)
{
    const uint32_t r = self->CountChainAtKey(player, kind, key, unflaggedCount, flaggedCount);
    /* not a tail call: the result is returned after this function's own ret 0x14 */
    S4R_NO_TAIL_JUMP();
    return r;
}
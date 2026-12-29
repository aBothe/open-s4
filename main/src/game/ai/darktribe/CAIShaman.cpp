/**
 * @file CAIShaman.cpp
 * @brief CAIShaman (namespace game::ai): the shaman's searches (slots 0 to 3) and the helpers 0x514000 and 0x514070.
 * @details
 *   Vtable 0x5F74DC. The searches are members Search, SearchByMask, NearestObject, FindNearby, BlockScore and ScanChain; the
 *   S4R_CAIShaman_* hooks are thunks to them. The class layout is partial (only the fields used so far).
 *   Slot 0 (0x514100, search for a kind, thiscall, five stack arguments, ret 0x14): sets the object fields (kind, team and mask of the
 *   kind, the start position and its cell record 0x5080F0); takes the sub-kind from the first building of the player (FirstObject
 *   0x426020; its object at +0x58 through 0x431AF0 scores 7 or 0x14) or else from one draw of the AI generator; tries the cell-count
 *   steps with the second generator at the game state's +0x4C; calls the chain scan 0x514070 for each bit of the flags. A found result
 *   is looked up through slot 2 (kinds 7 and 0x14) or slot 3 (kind 0x19).
 *   Slot 1 (0x514360, the search by mask, thiscall, four stack arguments, ret 0x10; the object is not read): the mask of the kind
 *   (dword table 0x807724, index = kind) is looked up; the search 0x51D1E0 is called with (*x, *y, radius, mask, &result), where result
 *   starts at -1. When the search returns more than 0, *x becomes the low word of the result, *y its high word (signed), and the function
 *   returns true; otherwise it returns false and leaves *x and *y as they were. 0x51D1E0 is not rebuilt (cdecl, five arguments; a family
 *   of more than 1300 instructions).
 *   Slot 2 (0x5143C0, the nearest object of a kind, thiscall, three stack arguments, ret 0xC; the object is not read): the first object
 *   is the first id of the cell's record (0x9040FC, at +2); the chain runs through the id at +0x2A, and each node's link for the kind is
 *   S4R_AINode_KindLink (0x49A9A0, rebuilt, a word at node + 0x130 + 2 * kind). The distance is game::map::HexDistance (rebuilt, 0x51BCA0)
 *   of the position difference; a candidate is kept when it is nearer than the best and its byte +0x45 is above its byte +0x46; its id (+8)
 *   is returned and its position written to the two pointers. Not reproduced: a kept id without a type 0x10 object (the original reads
 *   address 0x18; no valid id does that).
 *   Slot 3 (0x5144C0, FindNearby, thiscall, three stack arguments, ret 0xC): the first object of type 0x20 on the hex ring around the start
 *   cell, through the offsets at 0x66E6EC and the dispatch table 0x5145B8.
 *   BlockScore (0x514000, thiscall, two stack arguments, ret 8; only called by slot 0): the block of (x, y) is (y >> 4) * 64 + (x >> 4);
 *   two words of the block table 0x820324 (9 per block) give w1 (at the team entry +8) and w2; the search 0x51D1E0 is called with
 *   (x, y, 24, mask, null); the score is (count > 0 ? 100 : 0) + 8 * count - (w1 - w2).
 *   ScanChain (0x514070, thiscall, six stack arguments, ret 0x18; only called by slot 0): takes the first object of the kind from the
 *   building lists (0x426020 with the kind and the second key), walks the chain through +0x2A, and scores each object whose cell record
 *   equals the start cell (or when the flag is set) with BlockScore; the best score and its position go to the caller's out-pointers.
 *   Rebuilt helpers: S4R_AINode_KindLink (0x49A9A0, the node link of a kind) and S4R_CAIShaman_SubKindScore (0x431AF0, the sub-kind score,
 *   thiscall, ret 0). FirstObject and the cell record (0x5080F0) now call the rebuilt functions.
 *   Not reproduced by the seed runs: slot 0 and the block score are not reached on the specialist map in 20 s.
 */

/* game/ai/CAIShaman.cpp - CAIShaman: the shaman's searches (slots 0 to 3) */
#include "game/RingStepTable.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/roles/buildings/CManakopterHallRole.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/map/TileRecord.hpp"
#include "s4.h"
#include "game/ai/darktribe/CAIShaman.hpp"

/* 0x00514600 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else (the placement constructor
   keeps every field) */
void game::ai::darktribe::CAIShaman::SetVtableOnly()
{
    ::new (&game::ai::darktribe::CAIShaman::Instance()) game::ai::darktribe::CAIShaman(KeepFields{});
}

void CC_CDECL S4R_CAIShaman_SetVtableOnly()
{
    game::ai::darktribe::CAIShaman::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}
#include "game/map/CellIndex.hpp"
#include "game/PlayerTeams.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/map/HexDistance.hpp"
#include "util/CRandom.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/AIMaskTables.hpp"
#include "game/states/CStateGame.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/CPlayerManager.hpp"
#include "game/movement/WalkTables.hpp"

using game::simulation::DecoKind;

using game::simulation::ObjectFlags;

using game::roles::buildings::CManakopterHallRole;

namespace {

/* the search mask of each kind (a dword table, index = kind) */
/* the search (cdecl, five arguments: x, y, radius, mask, &result; returns the count, > 0 when it found something) */

/* the cell word of each cell (a pointer at 0x681DFC, indexed by y * width + x), the cell records (20 bytes, the first object id
   of the cell at +2), the node table (id to node) and the link of a node for a kind (0x49A9A0) */
/* the first object of a kind of the building lists (thiscall on 0x6E4F80, two stack arguments, ret 8), the cell record low word
   of a cell index (cdecl, one argument), and the map width used for the cell index (a variable at 0x7D8948) */
#define AI_SHAMAN_CELL_WIDTH     (static_cast<int32_t>(game::map::CellStride()))
/* the team table (a dword per kind), the key table (dword, index = rem + 4 * kind), the count table (dword per kind), the limit
   of the loop (a dword) and the object's score helper (thiscall on the object at +0x58, returns 7, 0x14 or other) */
static inline const uint32_t * AiShamanKeyTable()
{
    static constexpr uint32_t keys[16] = {41, 42, 4, 1, 3, 34, 31, 23, 22, 20, 34, 21, 11, 36, 82, 35}; /* 0x65FDD8 of the original */
    return keys;
}
static inline const uint32_t * AiShamanCountTable()
{
    static constexpr uint32_t counts[4] = {4, 4, 4, 4}; /* 0x65FE18 of the original */
    return counts;
}
#define AI_SHAMAN_LIMIT        (game::PlayerTeams::HighestPlayer())
/* the constants of slot 0: the player's building list kind of FirstObject, the object flag and the scores that pick a sub-kind,
   the generator threshold for sub-kind 3, and the kinds of the vtable searches (slot 2 for 7 and 0x14, slot 3 for 0x19) */
const uint32_t SHAMAN_PLAYER_KIND = 0x50;
const uint32_t SHAMAN_SCORE_SUB1 = 7;
const uint32_t SHAMAN_SCORE_SUB2 = 0x14;
const uint32_t SHAMAN_RANDOM_LIMIT = 0xB3330000u;
const uint32_t SHAMAN_FIND_KIND_SUB1 = 7;
const uint32_t SHAMAN_FIND_KIND_SUB2 = 0x14;
const uint32_t SHAMAN_FIND_KIND_SUB3 = 0x19;

} /* namespace */

/* 0x49A9A0 (thiscall, one stack argument kind, ret 4): the word of the node's link table for the kind (node + 0x130 + 2 * kind) */
uint32_t CC_THISCALL S4R_AINode_KindLink(void *node, uint32_t kind)
{
    return *reinterpret_cast<const uint16_t *>(static_cast<const uint8_t *>(node) + 0x130 + kind * 2);
}

/*
 * 0x431AF0 (thiscall, no stack arguments, ret 0; the object is the sub-object at +0x58 of a building): a = the game value at
 * 0x72C368 minus the object's +0x180, b = the value at 0x72C378 minus its +0x184. When a <= b the result is 0x14 with the
 * maximum b, otherwise 7 with a; the result is 0 when that maximum is not above 0.
 */
uint32_t CC_THISCALL S4R_CAIShaman_SubKindScore(void *obj)
{
    const auto *role = static_cast<const game::roles::buildings::CManakopterHallRole *>(obj);
    int32_t a = static_cast<int32_t>(CManakopterHallRole::SavedCounter180()) - static_cast<int32_t>(role->counter180);
    int32_t b = static_cast<int32_t>(CManakopterHallRole::SavedCounter184()) - static_cast<int32_t>(role->counter184);
    bool aNotAbove = (a <= b);
    int32_t best = aNotAbove ? b : a;
    uint32_t kind = aNotAbove ? 0x14u : 7u;
    return (best > 0) ? kind : 0u;
}

namespace {

/* the sub-kind of a slot 0 search: 1 or 2 when the first building's object scores 7 or 0x14 (no draw is taken), otherwise
   3 when one draw of the generator at 0x7D894C has its high word below SHAMAN_RANDOM_LIMIT, otherwise the kind itself */
int32_t ChooseSubKind(uint32_t kind)
{
    uint32_t first = static_cast<uint32_t>(S4R_CBuildingLists_FirstObject(&game::buildings::CBuildingLists::Instance(), static_cast<int>(kind), static_cast<int>(SHAMAN_PLAYER_KIND)));
    if (first != 0) {
        const auto *obj = static_cast<const game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[first]);
        if (obj->HasFlag(ObjectFlags::Bit25)) {
            uint32_t score = S4R_CAIShaman_SubKindScore(obj->role);
            if (score == SHAMAN_SCORE_SUB1)
                return 1;
            if (score == SHAMAN_SCORE_SUB2)
                return 2;
        }
    }
    util::CRandom *rng = AIRandomRef();
    if ((rng->Step() & 0xFFFF0000u) < SHAMAN_RANDOM_LIMIT)
        return 3;
    return static_cast<int32_t>(kind);
}

} /* namespace */

namespace game::ai::darktribe {

/* 0x514360 */
bool CAIShaman::SearchByMask(uint32_t kind, uint32_t radius, int32_t *x, int32_t *y)
{
    uint32_t result = 0xFFFFFFFFu;
    int32_t count = S4R_AIMapCell_CandidateSearch_51D1E0(*x, *y, radius, game::ai::AIMaskTables::SearchMasks()[kind], &result);
    if (count <= 0)
        return false;
    *x = static_cast<int32_t>(result & 0xFFFF);
    *y = static_cast<int32_t>(result >> 16);
    return true;
}

/*
 * 0x5143C0 (slot 2, thiscall with three stack arguments, ret 0xC; the object is not read): the nearest object of a kind to
 * the position (*x0, *y0). The first object is the first id of the cell's record, its node's link for the kind (0x49A9A0), and
 * it must be of type 0x10 (byte +0xA). The chain runs through the id at +0x2A of each object. For each object: its distance
 * from the position is game::map::HexDistance of its x (low word of +0x18) and y (high word, signed) differences; the object is kept
 * when that distance is below the best (initially 0xFFFFFF) and its byte +0x45 is above its byte +0x46; the kept object's id
 * is the id at +8. When an id was kept, its position is written to *x0 (low word) and *y0 (high word, signed) and the id is
 * returned; otherwise 0 is returned and nothing is written.
 * Not reproduced: when the kept id has no object of type 0x10, the original reads the position at address 0x18 (no valid
 * id does that); the port returns 0.
 */
uint32_t CAIShaman::NearestObject(int32_t *x0p, int32_t *y0p, uint32_t kind)
{
    int32_t x0 = *x0p;
    int32_t y0 = *y0p;
    uint32_t found = 0;
    int32_t bestDistance = 0xFFFFFF;

    uint16_t cell = (game::map::Landscape::Get().TileIds())[y0 * (game::map::Landscape::Get().Size()) + x0];
    uint16_t firstId = ::game::map::TileRecord::At(cell).EcoSector();
    if (firstId == 0)
        return 0;
    void *node = reinterpret_cast<void *const *>(game::ecosector::CEcoSectorManager::Instance().slots)[firstId];
    if (!node)
        return 0;
    uint16_t candidateId = S4R_AINode_KindLink(node, kind);
    const auto *cur = static_cast<const game::simulation::CPile *>(game::simulation::CObjectList::Instance()[candidateId]);
    if (cur && cur->kind != game::simulation::ObjectKind::Pile)
        cur = nullptr;

    while (cur) {
        const game::map::MapPosition pos = cur->pos;
        int32_t dx = pos.X() - x0;
        int32_t dy = pos.Y() - y0;
        int32_t distance = game::map::HexDistance(dx, dy);
        if (distance < bestDistance && cur->amountByte > cur->claimedItemCount) {
            bestDistance = distance;
            found = cur->id;
        }
        uint16_t next = cur->word2A;
        cur = static_cast<const game::simulation::CPile *>(game::simulation::CObjectList::Instance()[next]);
        if (cur && cur->kind != game::simulation::ObjectKind::Pile)
            cur = nullptr;
    }

    if (found == 0)
        return 0;
    const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[found];
    if (!obj || obj->kind != game::simulation::ObjectKind::Pile)
        return 0;
    const game::map::MapPosition pos = obj->pos;
    *x0p = pos.X();
    *y0p = pos.Y();
    return found;
}

/*
 * 0x514000 (thiscall, two stack arguments x and y, ret 8): the score of the 16 x 16 block of (x, y). The block is
 * (y >> 4) * 64 + (x >> 4). Two words of the block table (0x820324, 9 words per block) are read: w1 at the team entry
 * (+0x08) plus 9 * block, and w2 at 9 * block. The search 0x51D1E0 is called with (x, y, 24, mask, null) (the count only).
 * The score is (count > 0 ? 100 : 0) + 8 * count - (w1 - w2).
 */
int32_t CAIShaman::BlockScore(int32_t x, int32_t y)
{
    uint32_t block = static_cast<uint32_t>(((y >> 4) << 6) + (x >> 4));
    int32_t w1 = static_cast<uint16_t>(game::movement::WalkTables::CellShorts()[team + block * 9]);
    int32_t w2 = static_cast<uint16_t>(game::movement::WalkTables::CellShorts()[block * 9]);
    int32_t count = S4R_AIMapCell_CandidateSearch_51D1E0(x, y, 0x18, mask, nullptr);
    int32_t bonus = (count > 0) ? 100 : 0;
    return bonus + count * 8 - (w1 - w2);
}

/*
 * 0x514070 (thiscall, six stack arguments, ret 0x18): walks the objects of a kind (the first is FirstObject(player = kind, kind = key) of the
 * building lists, then the chain through the id at +0x2A). Each object's position is its packed word at +0x4C (x = low word,
 * y = high word, signed). Its cell is y * width + x (the width at 0x7D8948) and its record low word (0x5080F0) is compared with
 * the start cell (this->startCell): when it is equal, or the flag (the low byte of the sixth argument) is set, the block score
 * of the position (0x514000) is taken; when that score is above *bestScore, *bestScore, *xOut (x) and *yOut (y) are set.
 * The argument kind is the player of FirstObject and key its kind.
 */
void CAIShaman::ScanChain(uint32_t kind, uint32_t key, int32_t *xOut, int32_t *yOut, int32_t *bestScore, uint32_t anyCell)
{
    bool anyCellFlag = (static_cast<uint8_t>(anyCell) != 0);

    uint32_t id = static_cast<uint32_t>(S4R_CBuildingLists_FirstObject(&game::buildings::CBuildingLists::Instance(), static_cast<int>(kind), static_cast<int>(key)));
    if (id == 0)
        return;

    const auto *obj = static_cast<const game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id]);
    for (;;) {
        const game::map::MapPosition pos = static_cast<game::map::MapPosition>(obj->point4C);
        int32_t x = pos.X();
        int32_t y = pos.Y();
        const game::map::CellIndex cell = game::map::GridIndex(static_cast<uint32_t>(x), static_cast<uint32_t>(y), static_cast<uint32_t>(AI_SHAMAN_CELL_WIDTH));
        int32_t record = static_cast<int32_t>(game::ai::MapCellRecordLow(cell));

        if (record == startCell || anyCellFlag) {
            int32_t score = BlockScore(x, y);
            if (score > *bestScore) {
                *bestScore = score;
                *xOut = x;
                *yOut = y;
            }
        }

        uint16_t next = obj->nextInList;
        if (next == 0)
            break;
        obj = static_cast<const game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[next]);
    }
}

namespace {

/* per decoration kind from Wheat1 on: 0 is a match of FindNearby (0x5145B8, a table inside the code of the original) */
constexpr uint8_t kSkippedDecoKinds[47] = {
    0, 0, 0, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
};

} /* namespace */

/*
 * 0x5144C0 (slot 3, thiscall with three stack arguments, ret 0xC; `self` unused): searches the hex ring of offsets around
 * (*xp, *yp) for a cell whose object is of type 0x20 with a word at +0xC in 0xD1..0xFF whose dispatch byte (0x5145B8) is 0.
 * The offsets are the pairs at 0x66E6EC (4 bytes each: dx, dy, ring, index) and the kind selects the count (word at
 * 0x66E5BE + 4 * kind): the ring 0..count is searched. A cell is in range when both coordinates are below the map width
 * (0x6829A8, unsigned). The first matching cell is stored into *xp and *yp and its object id is kept; the id is returned
 * when another in-range cell comes after it, or when the ring is exhausted. Object ids come from the word table at
 * 0x6829A4 (indexed by y * width + x) and CObjectList.
 */
uint32_t CAIShaman::FindNearby(int32_t *xp, int32_t *yp, uint32_t kind)
{
    const int8_t *pairs = game::movement::WalkTables::Spiral();
    const uint16_t *cellIds = game::map::Landscape::Get().ObjectStore();

    int32_t x0 = *xp;
    int32_t y0 = *yp;
    uint32_t count = *reinterpret_cast<const uint16_t *>(::game::RingStepTable::Bytes(0x06u) + 4 * kind);
    uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    uint32_t found = 0;

    for (uint32_t k = 0; k <= count; ++k) {
        int32_t nx = x0 + pairs[4 * k];
        int32_t ny = y0 + pairs[4 * k + 1];
        if (!(static_cast<uint32_t>(nx) < width && static_cast<uint32_t>(ny) < width))
            continue;
        if (found != 0)
            return found;

        uint32_t id = cellIds[ny * width + nx];
        const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
        if (obj == nullptr || obj->kind != game::simulation::ObjectKind::DecoObject)
            continue;

        uint32_t t = static_cast<uint32_t>(obj->decoKind) - static_cast<uint32_t>(DecoKind::Wheat1);
        if (t > 0x2E || kSkippedDecoKinds[t] != 0)
            continue;

        found = id;
        *xp = nx;
        *yp = ny;
    }
    return found;
}

/* the cell-count steps of a search: for each bit of flags (step 1 to the limit at 0x8076D0), the chain scans of the step's
   keys: count - 1 keys from the draw's index upwards, then the key before the draw's index. The draw comes from the game
   state's generator (+0x4C). Returns true as soon as a scan has a best score above 0; (x, y) is then the scan's position. */
bool CAIShaman::SearchSteps(int32_t sel, uint32_t flags, uint32_t anyCell, int32_t &x, int32_t &y)
{
    uint32_t count = AiShamanCountTable()[sel];
    util::CRandom *stateRng = reinterpret_cast<util::CRandom *>(
        reinterpret_cast<uint8_t *>(game::states::game::CStateGame::Current()) + 0x4C);
    int32_t cnt = static_cast<int32_t>(count);
    int32_t r = static_cast<int32_t>((stateRng->Step() >> 16) % count);
    int32_t limit = AI_SHAMAN_LIMIT;

    int32_t best = 0;
    for (int32_t step = 1; step <= limit; ++step) {
        uint32_t half = (1u << (step & 31)) >> 1;
        if ((flags & half) == 0)
            continue;
        for (int32_t i = 0; i < cnt - 1; ++i) {
            int32_t rem = (r + i) % cnt;
            ScanChain(static_cast<uint32_t>(step), AiShamanKeyTable()[rem + 4 * sel], &x, &y, &best, anyCell);
        }
        if (best > 0)
            return true;
        int32_t rem = (r + cnt - 1) % cnt;
        ScanChain(static_cast<uint32_t>(step), AiShamanKeyTable()[rem + 4 * sel], &x, &y, &best, anyCell);
        if (best > 0)
            return true;
    }
    return false;
}

/* the nearest object of the sub-kind, looked up through the object's own vtable: slot 2 for sub-kinds 1 (kind 7) and 2
   (kind 0x14), slot 3 for sub-kind 3 (kind 0x19); (x, y) is read and written by the search */
void CAIShaman::NearestOfSubKind(int32_t sel, int32_t &x, int32_t &y)
{
    if (sel == 1 || sel == 2) {
        uint32_t k = (sel == 1) ? SHAMAN_FIND_KIND_SUB1 : SHAMAN_FIND_KIND_SUB2;
        NearestObject(&x, &y, k);
    } else if (sel == 3) {
        FindNearby(&x, &y, SHAMAN_FIND_KIND_SUB3);
    }
}

/*
 * 0x514100 (slot 0, thiscall with five stack arguments: kind, flags, xp, yp, anyCell; ret 0x14): the search for a kind near
 * the position (*xp, *yp). The start fields of the object are set first (kind, team and mask of the kind, the position and its
 * cell record low word from 0x5080F0). The sub-kind comes from ChooseSubKind; the object's start cell must be above 0; the
 * steps of SearchSteps look for a best score; when one is found the nearest object of the sub-kind is looked up
 * (NearestOfSubKind) and the position becomes the result. Otherwise the function returns false and writes no result.
 */
bool CAIShaman::Search(uint32_t kind, uint32_t flags, int32_t *xp, int32_t *yp, uint32_t anyCell)
{
    CAIShaman *s = this;
    s->kind = static_cast<int32_t>(kind);
    s->team = static_cast<uint32_t>(game::CPlayerManager::Team(kind));
    s->mask = game::ai::AIMaskTables::SearchMasks()[kind];
    s->startX = *xp;
    s->startY = *yp;
    const game::map::CellIndex cell = game::map::GridIndex(static_cast<uint32_t>(*xp), static_cast<uint32_t>(*yp), static_cast<uint32_t>(AI_SHAMAN_CELL_WIDTH));
    s->startCell = static_cast<int32_t>(game::ai::MapCellRecordLow(cell));

    int32_t sel = ChooseSubKind(kind);
    if (s->startCell <= 0)
        return false;

    int32_t x = 0;
    int32_t y = 0;
    if (!SearchSteps(sel, flags, anyCell, x, y))
        return false;
    NearestOfSubKind(sel, x, y);
    *xp = x;
    *yp = y;
    return true;
}

} /* namespace game::ai::darktribe */

/* hook entry points: the original calling conventions, the logic is in the members */
using game::ai::darktribe::CAIShaman;
static CAIShaman *Shaman(void *self) { return static_cast<CAIShaman *>(self); }

bool CC_THISCALL S4R_CAIShaman_Slot0(void *self, uint32_t kind, uint32_t flags, int32_t *xp, int32_t *yp, uint32_t anyCell) { return Shaman(self)->CAIShaman::Search(kind, flags, xp, yp, anyCell); }
bool CC_THISCALL S4R_CAIShaman_SearchByMask(void *self, uint32_t kind, uint32_t radius, int32_t *x, int32_t *y) { return Shaman(self)->CAIShaman::SearchByMask(kind, radius, x, y); }
uint32_t CC_THISCALL S4R_CAIShaman_NearestObject(void *self, int32_t *x0p, int32_t *y0p, uint32_t kind) { return Shaman(self)->CAIShaman::NearestObject(x0p, y0p, kind); }
int32_t CC_THISCALL S4R_CAIShaman_BlockScore(void *self, int32_t x, int32_t y) { return Shaman(self)->BlockScore(x, y); }
uint32_t CC_THISCALL S4R_CAIShaman_FindNearby(void *self, int32_t *xp, int32_t *yp, uint32_t kind) { return Shaman(self)->CAIShaman::FindNearby(xp, yp, kind); }
void CC_THISCALL S4R_CAIShaman_ScanChain(void *self, uint32_t kind, uint32_t key, int32_t *xOut, int32_t *yOut, int32_t *bestScore, uint32_t anyCell) { Shaman(self)->ScanChain(kind, key, xOut, yOut, bestScore, anyCell); }

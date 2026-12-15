/**
 * @file CAIShaman.cpp
 * @brief CAIShaman (namespace game::ai): the search by mask (slot 1, 0x514360)
 * @details
 *   0x514360 (thiscall, the object is not read; four stack arguments, ret 0x10): the mask of the kind (the dword table at
 *   0x807724, index = kind) is looked up; the search 0x51D1E0 is called with (*x, *y, radius, mask, &result), where result
 *   starts at -1. When the search returns more than 0, *x becomes the low word of the result, *y its high word (signed),
 *   and the function returns true; otherwise it returns false and leaves *x and *y as they were.
 *   0x51D1E0 is not rebuilt (cdecl, five arguments).
 */

/* game/ai/CAIShaman.cpp - CAIShaman: the search by mask (slot 1) */
#include "s4.h"
#include "game/ai/CAIShaman.hpp"
#include "util/HexDistance.hpp"
#include "util/CRandom.hpp"

namespace {

/* the search mask of each kind (a dword table, index = kind) */
#define AI_SHAMAN_MASK_TABLE   ((const uint32_t *)0x00807724)
/* the search (cdecl, five arguments: x, y, radius, mask, &result; returns the count, > 0 when it found something) */
#define FUN_0051D1E0_Search    ((int32_t (CC_CDECL *)(int32_t, int32_t, uint32_t, uint32_t, int32_t *))0x0051D1E0)

/* the cell word of each cell (a pointer at 0x681DFC, indexed by y * width + x), the cell records (20 bytes, the first object id
   of the cell at +2), the node table (id to node), the object table (id to object) and the link of a node for a kind (0x49A9A0) */
#define AI_SHAMAN_CELL_WORDS   (*reinterpret_cast<const uint16_t *const *>(0x00681DFC))
#define AI_SHAMAN_WIDTH        (*reinterpret_cast<const int32_t *>(0x006829A8))
#define AI_SHAMAN_CELL_RECORDS ((const uint8_t *)0x009040FC)
#define AI_SHAMAN_NODES        ((void *const *)0x007798A4)
#define AI_SHAMAN_OBJECTS      ((uint8_t *const *)0x00738A4C)
#define FUN_0049A9A0_Link      ((uint16_t (CC_THISCALL *)(void *node, uint32_t kind))0x0049A9A0)
/* the first object of a kind of the building lists (thiscall on 0x6E4F80, two stack arguments, ret 8), the cell record low word
   of a cell index (cdecl, one argument), and the map width used for the cell index (a variable at 0x7D8948) */
#define FUN_00426020_FirstObject ((uint32_t (CC_THISCALL *)(void *lists, uint32_t a, uint32_t b))0x00426020)
#define FUN_005080F0_RecordLow   ((uint32_t (CC_CDECL *)(uint32_t cell))0x005080F0)
#define AI_SHAMAN_CELL_WIDTH     (*reinterpret_cast<const int32_t *>(0x007D8948))
#define AI_SHAMAN_BUILDING_LISTS ((void *)0x006E4F80)
/* the team table (a dword per kind), the key table (dword, index = rem + 4 * kind), the count table (dword per kind), the limit
   of the loop (a dword) and the object's score helper (thiscall on the object at +0x58, returns 7, 0x14 or other) */
#define AI_SHAMAN_TEAM_TABLE   ((const uint32_t *)0x008076DC)
#define AI_SHAMAN_KEY_TABLE    ((const uint32_t *)0x0065FDD8)
#define AI_SHAMAN_COUNT_TABLE  ((const uint32_t *)0x0065FE18)
#define AI_SHAMAN_LIMIT        (*reinterpret_cast<const int32_t *>(0x008076D0))
#define FUN_00431AF0_Score     ((uint32_t (CC_THISCALL *)(void *obj))0x00431AF0)

} /* namespace */

/* 0x514360 */
bool CC_THISCALL S4R_CAIShaman_SearchByMask(void *self, uint32_t kind, uint32_t radius, int32_t *x, int32_t *y)
{
    (void)self;
    int32_t result = -1;
    int32_t count = FUN_0051D1E0_Search(*x, *y, radius, AI_SHAMAN_MASK_TABLE[kind], &result);
    if (count <= 0)
        return false;
    *x = static_cast<int32_t>(static_cast<uint32_t>(result) & 0xFFFF);
    *y = result >> 16;
    return true;
}

/*
 * 0x5143C0 (slot 2, thiscall with three stack arguments, ret 0xC; the object is not read): the nearest object of a kind to
 * the position (*x0, *y0). The first object is the first id of the cell's record, its node's link for the kind (0x49A9A0), and
 * it must be of type 0x10 (byte +0xA). The chain runs through the id at +0x2A of each object. For each object: its distance
 * from the position is util::HexDistance of its x (low word of +0x18) and y (high word, signed) differences; the object is kept
 * when that distance is below the best (initially 0xFFFFFF) and its byte +0x45 is above its byte +0x46; the kept object's id
 * is the id at +8. When an id was kept, its position is written to *x0 (low word) and *y0 (high word, signed) and the id is
 * returned; otherwise 0 is returned and nothing is written.
 * Not reproduced: when the kept id has no object of type 0x10, the original reads the position at address 0x18 (no valid
 * id does that); the port returns 0.
 */
uint32_t CC_THISCALL S4R_CAIShaman_NearestObject(void *self, int32_t *x0p, int32_t *y0p, uint32_t kind)
{
    (void)self;
    int32_t x0 = *x0p;
    int32_t y0 = *y0p;
    uint32_t found = 0;
    int32_t bestDistance = 0xFFFFFF;

    uint16_t cell = AI_SHAMAN_CELL_WORDS[y0 * AI_SHAMAN_WIDTH + x0];
    const uint8_t *record = AI_SHAMAN_CELL_RECORDS + static_cast<uint32_t>(cell) * 20;
    uint16_t firstId = *reinterpret_cast<const uint16_t *>(record + 2);
    if (firstId == 0)
        return 0;
    void *node = AI_SHAMAN_NODES[firstId];
    if (!node)
        return 0;
    uint16_t candidateId = FUN_0049A9A0_Link(node, kind);
    uint8_t *cur = AI_SHAMAN_OBJECTS[candidateId];
    if (cur && cur[0xA] != 0x10)
        cur = nullptr;

    while (cur) {
        uint32_t pos = *reinterpret_cast<const uint32_t *>(cur + 0x18);
        int32_t dx = static_cast<int32_t>(pos & 0xFFFF) - x0;
        int32_t dy = (static_cast<int32_t>(pos) >> 16) - y0;
        int32_t distance = util::HexDistance(dx, dy);
        if (distance < bestDistance && cur[0x45] > cur[0x46]) {
            bestDistance = distance;
            found = *reinterpret_cast<const uint16_t *>(cur + 8);
        }
        uint16_t next = *reinterpret_cast<const uint16_t *>(cur + 0x2A);
        cur = AI_SHAMAN_OBJECTS[next];
        if (cur && cur[0xA] != 0x10)
            cur = nullptr;
    }

    if (found == 0)
        return 0;
    uint8_t *obj = AI_SHAMAN_OBJECTS[found];
    if (!obj || obj[0xA] != 0x10)
        return 0;
    uint32_t pos = *reinterpret_cast<const uint32_t *>(obj + 0x18);
    *x0p = static_cast<int32_t>(pos & 0xFFFF);
    *y0p = static_cast<int32_t>(pos) >> 16;
    return found;
}

/*
 * 0x514000 (thiscall, two stack arguments x and y, ret 8): the score of the 16 x 16 block of (x, y). The block is
 * (y >> 4) * 64 + (x >> 4). Two words of the block table (0x820324, 9 words per block) are read: w1 at the team entry
 * (+0x08) plus 9 * block, and w2 at 9 * block. The search 0x51D1E0 is called with (x, y, 24, mask, null) (the count only).
 * The score is (count > 0 ? 100 : 0) + 8 * count - (w1 - w2).
 */
int32_t CC_THISCALL S4R_CAIShaman_BlockScore(void *self, int32_t x, int32_t y)
{
    game::ai::CAIShaman *shaman = static_cast<game::ai::CAIShaman *>(self);
    const uint16_t *blockWords = reinterpret_cast<const uint16_t *>(0x00820324);

    uint32_t block = static_cast<uint32_t>(((y >> 4) << 6) + (x >> 4));
    int32_t w1 = blockWords[shaman->team + block * 9];
    int32_t w2 = blockWords[block * 9];
    int32_t count = FUN_0051D1E0_Search(x, y, 0x18, shaman->mask, nullptr);
    int32_t bonus = (count > 0) ? 100 : 0;
    return bonus + count * 8 - (w1 - w2);
}

/*
 * 0x514070 (thiscall, six stack arguments, ret 0x18): walks the objects of a kind (the first is FirstObject(kind, kind) of the
 * building lists, then the chain through the id at +0x2A). Each object's position is its packed word at +0x4C (x = low word,
 * y = high word, signed). Its cell is y * width + x (the width at 0x7D8948) and its record low word (0x5080F0) is compared with
 * the start cell (this->startCell): when it is equal, or the flag (the low byte of the sixth argument) is set, the block score
 * of the position (0x514000) is taken; when that score is above *bestScore, *bestScore, *xOut (x) and *yOut (y) are set.
 * The second argument is the second key of FirstObject (not the kind).
 */
void CC_THISCALL S4R_CAIShaman_ScanChain(void *self, uint32_t kind, uint32_t key, int32_t *xOut, int32_t *yOut, int32_t *bestScore, uint32_t anyCell)
{
    game::ai::CAIShaman *shaman = static_cast<game::ai::CAIShaman *>(self);
    bool anyCellFlag = (static_cast<uint8_t>(anyCell) != 0);

    uint32_t id = FUN_00426020_FirstObject(AI_SHAMAN_BUILDING_LISTS, kind, key);
    if (id == 0)
        return;

    uint8_t *obj = AI_SHAMAN_OBJECTS[id];
    for (;;) {
        uint32_t pos = *reinterpret_cast<const uint32_t *>(obj + 0x4C);
        int32_t x = static_cast<int32_t>(pos & 0xFFFF);
        int32_t y = static_cast<int32_t>(pos) >> 16;
        uint32_t cell = static_cast<uint32_t>(y * AI_SHAMAN_CELL_WIDTH + x);
        int32_t record = static_cast<int32_t>(FUN_005080F0_RecordLow(cell));

        if (record == shaman->startCell || anyCellFlag) {
            int32_t score = S4R_CAIShaman_BlockScore(self, x, y);
            if (score > *bestScore) {
                *bestScore = score;
                *xOut = x;
                *yOut = y;
            }
        }

        uint16_t next = *reinterpret_cast<const uint16_t *>(obj + 0x2A);
        if (next == 0)
            break;
        obj = AI_SHAMAN_OBJECTS[next];
    }
}

/*
 * 0x5144C0 (slot 3, thiscall with three stack arguments, ret 0xC; `self` unused): searches the hex ring of offsets around
 * (*xp, *yp) for a cell whose object is of type 0x20 with a word at +0xC in 0xD1..0xFF whose dispatch byte (0x5145B8) is 0.
 * The offsets are the pairs at 0x66E6EC (4 bytes each: dx, dy, ring, index) and the kind selects the count (word at
 * 0x66E5BE + 4 * kind): the ring 0..count is searched. A cell is in range when both coordinates are below the map width
 * (0x6829A8, unsigned). The first matching cell is stored into *xp and *yp and its object id is kept; the id is returned
 * when another in-range cell comes after it, or when the ring is exhausted. Object ids come from the word table at
 * 0x6829A4 (indexed by y * width + x) and the object table at 0x738A4C.
 */
uint32_t CC_THISCALL S4R_CAIShaman_FindNearby(void *self, int32_t *xp, int32_t *yp, uint32_t kind)
{
    (void)self;
    const int8_t *pairs = reinterpret_cast<const int8_t *>(0x0066E6EC);
    const uint8_t *dispatch = reinterpret_cast<const uint8_t *>(0x005145B8);
    const uint16_t *cellIds = *reinterpret_cast<const uint16_t *const *>(0x006829A4);
    uint8_t *const *objects = reinterpret_cast<uint8_t *const *>(0x00738A4C);

    int32_t x0 = *xp;
    int32_t y0 = *yp;
    uint32_t count = *reinterpret_cast<const uint16_t *>(0x0066E5BE + 4 * kind);
    uint32_t width = *reinterpret_cast<const uint32_t *>(0x006829A8);
    uint32_t found = 0;

    for (uint32_t k = 0; k <= count; ++k) {
        int32_t nx = x0 + pairs[4 * k];
        int32_t ny = y0 + pairs[4 * k + 1];
        if (!(static_cast<uint32_t>(nx) < width && static_cast<uint32_t>(ny) < width))
            continue;
        if (found != 0)
            return found;

        uint32_t id = cellIds[ny * width + nx];
        uint8_t *obj = objects[id];
        if (obj == nullptr || obj[0xA] != 0x20)
            continue;

        uint32_t t = static_cast<uint32_t>(*reinterpret_cast<const uint16_t *>(obj + 0xC)) - 0xD1;
        if (t > 0x2E || dispatch[t] != 0)
            continue;

        found = id;
        *xp = nx;
        *yp = ny;
    }
    return found;
}

/*
 * 0x514100 (slot 0, thiscall with five stack arguments: kind, flags, xp, yp, anyCell; ret 0x14): the search for a kind near
 * the position (*xp, *yp). The start fields of the object are set first (team and mask of the kind, the position and its
 * cell record low word from 0x5080F0). A kind of the first building of the player's list (FirstObject(kind, 0x50)) decides
 * the sub-kind: its object at +0x58 scores 7 -> sel 1, or 0x14 -> sel 2; otherwise one draw of the generator at 0x7D894C
 * gives sel 3 when the high word is below 0xB3330000. sel stays the kind when neither applies. The search then tries the
 * cell-count steps of sel (the second generator at the game state's +0x4C, one draw for the start index) for each bit of
 * flags, up to the limit at 0x8076D0. When a chain scan finds something (its best score above 0) the nearest object of sel
 * is looked up through the object's vtable (slot 2 for sel 1 with 7 and sel 2 with 0x14, slot 3 for sel 3 with 0x19), and the
 * position becomes the result; otherwise the function returns false.
 */
bool CC_THISCALL S4R_CAIShaman_Slot0(void *self, uint32_t kind, uint32_t flags, int32_t *xp, int32_t *yp, uint32_t anyCell)
{
    game::ai::CAIShaman *s = static_cast<game::ai::CAIShaman *>(self);
    s->kind = static_cast<int32_t>(kind);
    s->team = AI_SHAMAN_TEAM_TABLE[kind];
    s->mask = AI_SHAMAN_MASK_TABLE[kind];
    s->startX = *xp;
    s->startY = *yp;
    uint32_t cell = static_cast<uint32_t>(AI_SHAMAN_CELL_WIDTH) * static_cast<uint32_t>(*yp) + static_cast<uint32_t>(*xp);
    s->startCell = static_cast<int32_t>(FUN_005080F0_RecordLow(cell));

    int32_t sel = static_cast<int32_t>(kind);
    bool decided = false;
    uint32_t first = FUN_00426020_FirstObject(AI_SHAMAN_BUILDING_LISTS, kind, 0x50);
    if (first != 0) {
        uint8_t *obj = AI_SHAMAN_OBJECTS[first];
        if ((*reinterpret_cast<uint32_t *>(obj + 0x14) & 0x2000000u) != 0) {
            uint32_t score = FUN_00431AF0_Score(*reinterpret_cast<void **>(obj + 0x58));
            if (score == 7) {
                sel = 1;
                decided = true;
            } else if (score == 0x14) {
                sel = 2;
                decided = true;
            }
        }
    }
    if (!decided) {
        util::CRandom *rng = *reinterpret_cast<util::CRandom **>(0x007D894C);
        uint32_t seed = rng->Step();
        if ((seed & 0xFFFF0000u) < 0xB3330000u)
            sel = 3;
    }

    if (s->startCell <= 0)
        return false;

    uint32_t count = AI_SHAMAN_COUNT_TABLE[sel];
    util::CRandom *stateRng = reinterpret_cast<util::CRandom *>(
        reinterpret_cast<uint8_t *>(*reinterpret_cast<void **>(0x00A32A04)) + 0x4C);
    int32_t cnt = static_cast<int32_t>(count);
    int32_t r = static_cast<int32_t>((stateRng->Step() >> 16) % count);

    int32_t limit = AI_SHAMAN_LIMIT;
    if (limit < 1)
        return false;

    int32_t L10 = 0, L14 = 0, L18 = 0;
    for (int32_t i1 = 1; i1 <= limit; ++i1) {
        uint32_t half = (1u << (i1 & 31)) >> 1;
        if ((flags & half) == 0)
            continue;
        for (int32_t i = 0; i < cnt - 1; ++i) {
            int32_t rem = (r + i) % cnt;
            S4R_CAIShaman_ScanChain(self, static_cast<uint32_t>(i1), AI_SHAMAN_KEY_TABLE[rem + 4 * sel], &L10, &L14, &L18, anyCell);
        }
        if (L18 > 0)
            goto found;
        {
            int32_t rem = (r + cnt - 1) % cnt;
            S4R_CAIShaman_ScanChain(self, static_cast<uint32_t>(i1), AI_SHAMAN_KEY_TABLE[rem + 4 * sel], &L10, &L14, &L18, anyCell);
        }
        if (L18 > 0)
            goto found;
    }
    return false;

found:
    if (sel == 1 || sel == 2) {
        uint32_t k = (sel == 1) ? 7u : 0x14u;
        reinterpret_cast<uint32_t (CC_THISCALL *)(void *, int32_t *, int32_t *, uint32_t)>(VFUNC(self, 2))(self, &L10, &L14, k);
    } else if (sel == 3) {
        reinterpret_cast<uint32_t (CC_THISCALL *)(void *, int32_t *, int32_t *, uint32_t)>(VFUNC(self, 3))(self, &L10, &L14, 0x19u);
    }
    *xp = L10;
    *yp = L14;
    return true;
}

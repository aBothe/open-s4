/**
 * @file CAIAgentGeologists.cpp
 * @brief CAIAgentGeologists (namespace game::ai): the tick (slot 1, 0x505810).
 */

/*
 * CAIAgentGeologists.cpp - the geologist agent (CAIAgentGeologists.hpp). Rebuilt: the tick (0x505810).
 *
 * The tick has two passes over the owner's data:
 *   1. The list at (owner+0x3C)+0x10 (nodes: id word at +0, next at +0x10). For each node whose object kind (ObjectWordC) is
 *      0x31, 0x514910 (on the list's owner) and 0x514870 (on the candidate list at owner+0x914) are called with the node's id.
 *   2. The candidate list at owner+0x914 (count at +0xC, head at +0x10, nodes with the id word at +0, a time stamp at +4 and
 *      next at +0x10). If the count is 0 or less, the tick returns 0x80. Otherwise, up to 10 candidates are looked at: a
 *      candidate is skipped when its time stamp is recent (time stamp + 0x1F4 > the game's time at 0x7D8950) and its object
 *      is not of kind 0x11. Otherwise its time stamp is set, its position is packed into a record (0x5055D0), and a cell near
 *      it is searched (0x505620 walks the cells around the record; each cell must be of kind 20, have the table value T of
 *      the player at 0x807724, and pass the nibble test). A found cell, or the owner's own position when no cell is found,
 *      gets the object created (0x5085F0), and the candidate counts as used.
 *
 * Boundary (kept as calls to the originals): 0x5085F0. The owner call 0x514910 and the candidate call 0x514870 are rebuilt as CAITaskForce::RemoveCandidate and AddCandidate, reached at their addresses. The record fill 0x5055D0 is rebuilt
 * as CAIAgentGeologists::FillRecord, the cell step 0x505620 as CAIAgentGeologists::NextCell.
 * Rebuilt leaves used: game::ai::ObjectWordC, ObjectListKindIs11, ObjectPackedPosition, MapCellRecordLow, MapCellRecordNibble,
 * MapCellIsRock.
 */
#include "s4.h"
#include "game/map/MapPosition.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/agents/CAIAgentGeologists.hpp"
#include "game/map/CellIndex.hpp"

using game::ai::agents::CAIAgentGeologists;

namespace {

/* the record type lives in CAIAgentGeologists (GeoRecord, in the header) */
using GeoRecord = CAIAgentGeologists::GeoRecord;

/* the two 16-bit tables FillRecord reads (stride 4); the end index is clamped to kRecordEndClamp when it is kRecordEndLimit or more */
constexpr uint32_t kRecordStartTable = 0x0066E5BC;
constexpr uint32_t kRecordEndTable = 0x0066E5BE;
constexpr uint32_t kRecordEndLimit = 0x4B;
constexpr uint32_t kRecordEndClamp = 0x4A;
/* the walk tables of NextCell: signed bytes with stride 4 (the x step at kCellDxTable, the y step at kCellDyTable) */
constexpr uint32_t kCellDxTable = 0x0066E6EC;
constexpr uint32_t kCellDyTable = 0x0066E6ED;

/* boundary calls: the originals, with their conventions (thiscall with ecx = the object; the stack arguments as the listing) */
#define FUN_00514910_Owner ((uint32_t (CC_THISCALL *)(void *owner, uint32_t id))0x00514910)
#define FUN_00514870_Candidate ((uint32_t (CC_THISCALL *)(void *list, uint32_t id, uint32_t arg))0x00514870)
#define FUN_005085F0_Create ((void (CC_CDECL *)(uint32_t id, uint32_t x, uint32_t y, uint32_t flag))0x005085F0)

/* the game's map stride (the cell index is y * stride + x) and the game time */
uint8_t *Ptr(uint8_t *base, uint32_t offset)
{
    return *reinterpret_cast<uint8_t **>(base + offset);
}

uint32_t Dword(const uint8_t *base, uint32_t offset)
{
    return *reinterpret_cast<const uint32_t *>(base + offset);
}

} /* namespace */

namespace game::ai::agents {
/* 0x505620 (ret 8): NextCell. The record in ecx holds the packed position (x, y) and the start and end indexes. The walk
   takes a step from the start index: x + dx and y + dy (signed bytes at kCellDxTable and kCellDyTable, stride 4), and the
   index moves on by index + (index >> 5) + 1. The first step whose coordinates are both below the grid width (unsigned)
   is the answer: the record's start index keeps the moved-on index and the cell goes to the outputs. When no step is
   inside, the start index keeps the last moved-on value and both outputs are 0. The width is the grid stride. */
bool CAIAgentGeologists::NextCell(GeoRecord *rec, uint32_t *x, uint32_t *y)
{
    const uint32_t width = game::map::CellStride();
    int32_t index = static_cast<int32_t>(rec->startIndex);
    const int32_t end = static_cast<int32_t>(rec->endIndex);
    while (index <= end) {
        const uint32_t dx = static_cast<uint32_t>(static_cast<int32_t>(*reinterpret_cast<const int8_t *>(kCellDxTable + static_cast<uint32_t>(index) * 4)));
        const uint32_t dy = static_cast<uint32_t>(static_cast<int32_t>(*reinterpret_cast<const int8_t *>(kCellDyTable + static_cast<uint32_t>(index) * 4)));
        const uint32_t xc = rec->x + dx;
        const uint32_t yc = rec->y + dy;
        index = index + (index >> 5) + 1;
        if (xc < width && yc < width) {
            rec->startIndex = static_cast<uint32_t>(index);
            *x = xc;
            *y = yc;
            return true;
        }
    }
    rec->startIndex = static_cast<uint32_t>(index);
    *x = 0;
    *y = 0;
    return false;
}

/* 0x5055D0 (ret 0xC): FillRecord. The record is in ecx (the out pointer). The stack holds the packed position (x in the low
   word, y in the high word, signed), then the start and the end index, which select table words at kRecordStartTable and
   kRecordEndTable (stride 4). The end index is clamped first. Nothing here uses the object, so it is static. */
void CAIAgentGeologists::FillRecord(GeoRecord *rec, uint32_t position, uint32_t startIndex, uint32_t endIndex)
{
    rec->x = position & 0xFFFF;
    rec->y = static_cast<uint32_t>(static_cast<int32_t>(position) >> 16);
    if (endIndex >= kRecordEndLimit)
        endIndex = kRecordEndClamp;
    rec->endIndex = *reinterpret_cast<const uint16_t *>(kRecordEndTable + endIndex * 4);
    rec->startIndex = *reinterpret_cast<const uint16_t *>(kRecordStartTable + startIndex * 4);
}

/* 0x505810 (ret 8): slot 1, the tick. Returns 0x80 when the candidate list is empty, else 0. */
uint32_t CAIAgentGeologists::Tick(uint32_t arg1, uint32_t arg2)
{
    (void)arg1;
    (void)arg2;
    uint8_t *owner = Ptr(reinterpret_cast<uint8_t *>(this), 0x24);
    uint8_t *list = Ptr(owner, 0x3C);
    uint8_t *candidates = owner + 0x914;

    /* pass 1: the list's nodes of kind 0x31 */
    for (uint8_t *node = Ptr(list, 0x10); node != nullptr;) {
        uint8_t *next = Ptr(node, 0x10);
        uint32_t id = *reinterpret_cast<uint16_t *>(node);
        if (game::ai::ObjectWordC(id) == 0x31) {
            FUN_00514910_Owner(list, id);
            FUN_00514870_Candidate(candidates, id, 0);
        }
        node = next;
    }

    if (static_cast<int32_t>(Dword(candidates, 0xC)) <= 0)
        return 0x80;

    /* pass 2: the candidates */
    uint8_t *node = Ptr(candidates, 0x10);
    const uint32_t time = GAME_VAR(uint32_t, 0x007D8950);
    int32_t        used = 0;
    const uint32_t playerValue = Dword(Ptr(owner, 4), 0xC);
    const uint32_t T = GAME_VAR(uint32_t, 0x00807724 + playerValue * 4);
    const uint32_t stride = game::map::CellStride();

    while (node != nullptr && used < 10) {
        uint32_t id = *reinterpret_cast<uint16_t *>(node);
        uint32_t stamp = Dword(node, 4);

        bool skip = false;
        if (stamp + 0x1F4 > time) {
            if (game::ai::ObjectListKindIs11(id) == 0)
                skip = true;
        }

        if (!skip) {
            *reinterpret_cast<uint32_t *>(node + 4) = time;
            const game::map::MapPosition position = game::ai::ObjectPackedPosition(id);
            GeoRecord rec = {};
            FillRecord(&rec, static_cast<uint32_t>(static_cast<int>(position)), 0xC, 0x32);

            bool created = false;
            for (;;) {
                uint32_t x1 = 0;
                uint32_t y1 = 0;
                if (!NextCell(&rec, &x1, &y1)) {
                    /* no cell found: the owner's own position, flag 0 */
                    FUN_005085F0_Create(id, Dword(owner, 0xF8), Dword(owner, 0xFC), 0);
                    created = true;
                    break;
                }
                const game::map::CellIndex cell = game::map::GridIndex(x1, y1, stride);
                if (game::ai::MapCellIsRock(cell) == 0)
                    continue;
                if (game::ai::MapCellRecordLow(cell) == T) {
                    uint32_t n = game::ai::MapCellRecordNibble(cell);
                    if ((T & ((1u << n) >> 1)) == 0) {
                        FUN_005085F0_Create(id, x1, y1, 1);
                        created = true;
                        break;
                    }
                }
                /* the row scan: x1+1 .. min(x1+13, stride-1) in the same row */
                uint32_t limit = x1 + 13;
                if (limit >= stride)
                    limit = stride - 1;
                bool found = false;
                for (uint32_t x = x1 + 1; x <= limit; ++x) {
                    const game::map::CellIndex c2 = game::map::GridIndex(x, y1, stride);
                    if (game::ai::MapCellIsRock(c2) == 0)
                        continue;
                    if (game::ai::MapCellRecordLow(c2) != T)
                        continue;
                    uint32_t n2 = game::ai::MapCellRecordNibble(c2);
                    if ((T & ((1u << n2) >> 1)) == 0) {
                        FUN_005085F0_Create(id, x, y1, 1);
                        found = true;
                        break;
                    }
                }
                if (found) {
                    created = true;
                    break;
                }
                /* the row had no cell: the next neighbour */
            }
            if (created)
                ++used;
        }
        node = Ptr(node, 0x10);
    }
    return 0;
}
} /* namespace game::ai::agents */

/* hook entry points: thin thunks to the members */
uint32_t CC_THISCALL S4R_CAIAgentGeologists_Tick(CAIAgentGeologists *self, uint32_t arg1, uint32_t arg2) { return self->Tick(arg1, arg2); }
void CC_THISCALL S4R_CAIAgentGeologists_FillRecord(CAIAgentGeologists::GeoRecord *rec, uint32_t position, uint32_t startIndex, uint32_t endIndex)
{
    CAIAgentGeologists::FillRecord(rec, position, startIndex, endIndex);
}
bool CC_THISCALL S4R_CAIAgentGeologists_NextCell(CAIAgentGeologists::GeoRecord *rec, uint32_t *x, uint32_t *y)
{
    return CAIAgentGeologists::NextCell(rec, x, y);
}

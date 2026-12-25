/* game/LoadMapCellMaps.cpp - 0x402790 (cdecl, three stack arguments: the map, the chunk id and the map size in cells; plain
 * ret 0). The name is a guess.
 *
 * The original, in order (the offsets in the comments are of the records, 4 bytes per cell):
 *   1. 0x4015E0(size): the cell maps are set up for size x size cells (cdecl, one argument, ret 0; exception-framed, not rebuilt).
 *   2. FindChunk(chunkId, 0, &count, 0) gives the records of the chunk (count not used); FindChunk(6, 0, &count, 0) gives chunk 6.
 *   3. For each cell i in row-major order (size * size cells, one running index over all rows):
 *      - the terrain record (Landscape::Dwords) takes the dword of the chunk record;
 *      - the tile word (TileIds) takes byte +1 of the chunk 6 record when the terrain kind (byte +1 of the terrain record) is
 *        above 8 (unsigned), else 0;
 *      - the step byte (StepFlags) is set from byte +2 of both records and the kind byte of the chunk record (see the code);
 *      - the flag byte (CellFlags) takes byte +2 of the chunk 6 record, with 4 OR-ed in when byte +2 of the chunk record has
 *        0x40.
 *   4. The tiling object (CTiling::Current, virtual slot 0 = Init, thiscall, seven stack arguments, ret 0x1C) gets
 *      (size, cells, flags, tile words, pass words, chain tail, 1).
 *   5. ReleaseChunk(chunkId, 0) on the map.
 *   6. For each cell of size x size (row-major, the same record stride): a record type byte other than 0, 0xD1, 0xD2, 0xA2
 *      and 0xD3 calls CDecoObjects::RemoveAt(x, y, type, 0, 1); byte +3 of the record, when nonzero, goes to the level bytes
 *      at y * width + x (width = Size() of the landscape).
 *   7. ReleaseChunk(6, 0) on the map.
 *
 * The original's frame has no unwind action, so nothing is guarded here.
 */
#include "s4.h"
#include "game/LoadMapCellMaps.hpp"
#include "CWorldManager.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "io/CMapFile.hpp"

namespace {

constexpr uint32_t kTileChunkId = 6;      /* the second chunk: its records give the tile bytes and the flags */
constexpr uint32_t kRecordStride = 4;     /* bytes per record */
constexpr uint8_t kKindThreshold = 8;     /* a terrain kind above this takes the tile byte */
constexpr uint8_t kStepKindA = 0x1C;      /* byte +1 of the chunk record, first special kind */
constexpr uint8_t kStepKindB = 0x1D;      /* byte +1 of the chunk record, second special kind */

/* the record types that get no RemoveAt call (the zero type and four others) */
bool IsSkippedRecordType(uint32_t type)
{
    return type == 0 || type == 0xD1 || type == 0xD2 || type == 0xA2 || type == 0xD3;
}

} // namespace

/* 0x402790 (cdecl, three stack arguments; ret 0) */
void CC_CDECL S4R_LoadMapCellMaps_402790(io::CMapFile *map, uint32_t chunkId, int32_t size)
{
    /* 1. the cell maps for size x size cells (0x4015E0: cdecl, one argument, ret 0; not rebuilt) */
    reinterpret_cast<void(CC_CDECL *)(int32_t)>(0x004015E0)(size);

    /* 2. the records of the two chunks (FindChunk: thiscall, four arguments, ret 0x10) */
    uint32_t chunkCount = 0;
    uint8_t *const records = map->FindChunk(chunkId, 0, &chunkCount, nullptr);
    uint32_t tileCount = 0;
    uint8_t *const tileRecords = map->FindChunk(kTileChunkId, 0, &tileCount, nullptr);

    /* 3. the cell loop (row by row, one running cell index over all rows; a non-positive size does nothing) */
    if (size > 0) {
        const ::game::map::Landscape land = ::game::map::Landscape::Get();
        uint8_t *const steps = land.StepFlags();
        uint8_t *const flags = land.CellFlags();
        uint16_t *const tiles = land.TileIds();
        uint32_t *const dwords = land.Dwords();
        const uint8_t *const kinds = land.Bytes();

        uint32_t cell = 0;
        for (int32_t row = 0; row < size; ++row) {
            for (int32_t col = 0; col < size; ++col, ++cell) {
                const uint32_t offset = cell * kRecordStride;
                const uint8_t *const rec = records + offset;
                const uint8_t *const tileRec = tileRecords + offset;

                dwords[cell] = *reinterpret_cast<const uint32_t *>(rec);

                /* the tile word: byte +1 of the chunk 6 record above the kind threshold (the kind is the cell's terrain byte) */
                if (kinds[offset + 1] > kKindThreshold)
                    tiles[cell] = static_cast<uint16_t>(tileRec[1]);
                else
                    tiles[cell] = 0;

                /* the flag byte: byte +2 of chunk 6, plus 4 when byte +2 of the chunk record has 0x40 */
                uint8_t al = tileRec[2];
                if (rec[2] & 0x40)
                    al |= 4;

                /* the step byte: the 2 bit of al selects the first case; otherwise the chunk record's kind byte */
                uint8_t bl;
                if (al & 2) {
                    bl = steps[cell] | 7;
                } else if (rec[1] == kStepKindA) {
                    bl = (steps[cell] & 0xF9) | 1;
                } else if (rec[1] == kStepKindB) {
                    /* the original stores (step & 0xF8) first and reads the byte again: the low three bits are then zero */
                    steps[cell] = steps[cell] & 0xF8;
                    bl = (steps[cell] & 7) | 0x78;
                } else {
                    bl = (steps[cell] & 0xFA) | 2;
                }
                steps[cell] = bl;
                flags[cell] = al;
            }
        }
    }

    /* 4. the tiling object's virtual slot 0 (CTiling::Init): size, the cell records, the flag bytes, the tile words, the pass
     *    words, the chain tail and the sector flag 1. The globals are read at this point, as the original reads them. */
    ::game::map::CTiling *const tiling = ::game::map::CTiling::Current();
    const ::game::map::Landscape land = ::game::map::Landscape::Get();
    tiling->CallInit(size, land.Cells(), land.CellFlags(), land.TileIds(), land.PassWords(), CWorldManager::ChainTail(), 1);

    /* 5. */
    map->ReleaseChunk(chunkId, 0);

    /* 6. the deco objects and the level bytes, row by row over the chunk 6 records */
    if (size > 0) {
        const uint8_t *row6 = tileRecords;
        for (int32_t y = 0; y < size; ++y) {
            for (int32_t x = 0; x < size; ++x) {
                const uint8_t type = row6[0];
                if (!IsSkippedRecordType(type))
                    ::game::simulation::CDecoObjects::Instance().RemoveAt(x, y, type, 0, 1);

                const uint8_t level = row6[3];
                if (level != 0) {
                    const int32_t width = ::game::map::Landscape::Get().Size();
                    ::game::map::Landscape::Get().LevelBytes()[y * width + x] = level;
                }
                row6 += kRecordStride;
            }
        }
    }

    /* 7. */
    map->ReleaseChunk(kTileChunkId, 0);
}

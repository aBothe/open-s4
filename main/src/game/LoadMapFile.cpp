/* game/LoadMapFile.cpp - 0x4022D0 (cdecl, two stack arguments: the chunk file and the map size; returns true). The name is a
 * guess. The original, in order (W is the map width at 0x6829A8, N the cell limit at 0x6829AC; every chunk is read with the
 * chunk finder 0x4043E0 (id, 0, count, none) and closed with ReleaseChunk 0x404780 (id, 0)):
 *   1. 0x4015E0(size): the cell maps are set up for size x size cells (cdecl, not rebuilt).
 *   2. A temporary buffer of W * W bytes (operator new, zeroed). Chunk 0xD2 is copied into it (W * W bytes).
 *   3. For i < N: the tile word TileIds[i] takes byte i of the buffer. The buffer is freed.
 *   4. PassWords (2 * N bytes) is zeroed.
 *   5. Chunks copied whole into their arrays: 0xC8 into Cells (4 * W * W), 0xCD into CellFlags (W * W), 0xCA into CellWords
 *      (2 * W * W), 0xC9 into ObjectStore (2 * W * W), 0xCF into LevelBytes (W * W), 0xD1 into StepFlags (W * W).
 *   6. The icon layer (0x681CEC, a TSparseMapU8) loads chunk 0xCC: virtual slot 0 with (file, 0xCC).
 *   7. The tiling object (CTiling::Current) gets virtual slot 0 (Init) with (size, Cells, CellFlags, TileIds, PassWords,
 *      ChainTail, 0). The original pushes these in the order of the arguments; the last one is 0.
 * The temporary buffer is guarded by an UnwindGuard (the original's unwind action frees it while it is alive).
 */
#include "s4.h"
#include "UnwindGuard.hpp"
#include "game/LoadMapFile.hpp"
#include "CWorldManager.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/Landscape.hpp"
#include "game/movement/WalkTables.hpp"
#include "io/CMapFile.hpp"
#include "util/TSparseMapU8.hpp"

namespace {

constexpr uint32_t kChunkTileBytes = 0xD2;   /* one byte per cell: the tile bytes of the TileIds table */
constexpr uint32_t kChunkCells = 0xC8;       /* four bytes per cell: the cell records (Landscape::Cells) */
constexpr uint32_t kChunkCellFlags = 0xCD;   /* one byte per cell */
constexpr uint32_t kChunkCellWords = 0xCA;   /* two bytes per cell */
constexpr uint32_t kChunkObjectStore = 0xC9; /* two bytes per cell */
constexpr uint32_t kChunkLevelBytes = 0xCF;  /* one byte per cell */
constexpr uint32_t kChunkStepFlags = 0xD1;   /* one byte per cell */
constexpr uint32_t kChunkIconLayer = 0xCC;   /* read by the icon layer (TSparseMapU8::LoadChunk) */

/* the chunk finder and the release (CMapFile::FindChunk 0x4043E0 and ReleaseChunk 0x404780): the chunk is copied whole into
 * dest, then released. The original gives the chunk finder a stack slot for the count; it is not read here. */
void CopyChunkWhole(io::CMapFile *f, uint32_t id, void *dest, uint32_t bytes)
{
    uint32_t count = 0;
    const uint8_t *const records = f->FindChunk(id, 0, &count, nullptr);
    __builtin_memcpy(dest, records, bytes);
    f->ReleaseChunk(id, 0);
}

} // namespace

/* 0x4022D0 (cdecl, two stack arguments; ret; returns true) */
bool CC_CDECL S4R_LoadMapFile_4022D0(io::CMapFile *f, int32_t size)
{
    /* 1. the cell maps for size x size cells (0x4015E0: cdecl, one argument; not rebuilt) */
    reinterpret_cast<void(CC_CDECL *)(int32_t)>(0x004015E0)(size);

    /* 2. the temporary tile byte buffer: W * W bytes, zeroed, then the chunk 0xD2 */
    const uint32_t width = static_cast<uint32_t>(::game::map::Landscape::SizeGlobal());
    const uint32_t cellCount = width * width;
    uint8_t *tileBytes = static_cast<uint8_t *>(msvc6::OperatorNew(cellCount));
    msvc6::UnwindGuard freeTileBytes([&] { msvc6::OperatorDelete(tileBytes); });
    __builtin_memset(tileBytes, 0, cellCount);
    CopyChunkWhole(f, kChunkTileBytes, tileBytes, cellCount);

    /* 3. the tile words: TileIds[i] takes byte i of the buffer, for i below the cell limit; then the buffer is freed */
    const int32_t cellLimit = ::game::movement::WalkTables::CellLimit();
    uint16_t *const tileIds = ::game::map::Landscape::Get().TileIds();
    for (int32_t i = 0; i < cellLimit; ++i)
        tileIds[i] = static_cast<uint16_t>(tileBytes[i]);
    if (tileBytes)
        msvc6::OperatorDelete(tileBytes);
    freeTileBytes.Dismiss();

    /* 4. the pass words (PassWords, a word per cell) are zeroed: 2 * cellLimit bytes */
    __builtin_memset(::game::map::Landscape::Get().PassWords(), 0, static_cast<uint32_t>(cellLimit) * 2);

    /* 5. the cell arrays, each filled from its chunk */
    CopyChunkWhole(f, kChunkCells, ::game::map::Landscape::Get().Cells(), cellCount * 4);
    CopyChunkWhole(f, kChunkCellFlags, ::game::map::Landscape::Get().CellFlags(), cellCount);
    CopyChunkWhole(f, kChunkCellWords, ::game::map::Landscape::Get().CellWords(), cellCount * 2);
    CopyChunkWhole(f, kChunkObjectStore, ::game::map::Landscape::Get().ObjectStore(), cellCount * 2);
    CopyChunkWhole(f, kChunkLevelBytes, ::game::map::Landscape::Get().LevelBytes(), cellCount);
    CopyChunkWhole(f, kChunkStepFlags, ::game::map::Landscape::Get().StepFlags(), cellCount);

    /* 6. the icon layer (a TSparseMapU8 at 0x681CEC) loads chunk 0xCC: virtual slot 0 (thiscall, file and id; ret 8) */
    void *const iconLayer = util::TSparseMapU8::IconLayer();
    reinterpret_cast<uint8_t(CC_THISCALL *)(void *, io::CMapFile *, uint32_t)>(VFUNC(iconLayer, 0))(iconLayer, f,
                                                                                                    kChunkIconLayer);

    /* 7. the tiling object's virtual slot 0 (CTiling::Init): size, the cells, the flag bytes, the tile words, the pass words,
     *    the chain tail and the sector flag 0 */
    ::game::map::CTiling *const tiling = ::game::map::CTiling::Current();
    const ::game::map::Landscape land = ::game::map::Landscape::Get();
    tiling->CallInit(size, land.Cells(), land.CellFlags(), land.TileIds(), land.PassWords(), CWorldManager::ChainTail(), 0);

    return true;
}

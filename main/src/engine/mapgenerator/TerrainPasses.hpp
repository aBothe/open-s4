/*
 * TerrainPasses.hpp - engine::mapgenerator::TerrainPasses: the terrain passes of MapGenerator.dll (image base 0x1A800000) that work over
 * the global grids. The DLL globals are read through the accessors below, at the places where the original reads them, so the data
 * layout stays the DLL's.
 *
 * Globals:      0x1A809020 height threshold (byte)     0x1A809034 map side (dword)
 *               0x1A809058 map object (vtable slot 3 gives the side for the size pass)
 *               0x1A80905C primary grid of Cell        0x1A809060 secondary grid of Cell
 *               0x1A80907C random state (RandomState)
 * Functions (cdecl, the arguments are dwords; the byte arguments are the low byte):
 *   0x1A8059E0 GetRandomMapGeneratorInterfaceVersion  0x1A8059F0 ConvertEdgeKind        0x1A805AF0 ExpandKindRandomly
 *   0x1A805DB0 ReplaceKindInside                      0x1A805E10 TransposeGridsAboveDiagonal
 *   0x1A805E70 MirrorGridsAntiDiagonal                0x1A805EF0 SmoothHeights
 */
#ifndef S4R_ENGINE_MAPGENERATOR_TERRAINPASSES_HPP
#define S4R_ENGINE_MAPGENERATOR_TERRAINPASSES_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/CellKind.hpp"
#include "msvc6.h"

namespace engine {
namespace mapgenerator {

class TerrainPasses {
public:
    /* one grid cell (4 bytes): the height in byte 0, the kind in byte 1, two more bytes */
    struct Cell {
        uint8_t Height; /* +0 */
        engine::CellKind Kind;   /* +1 */
        uint8_t Unk2;   /* +2 */
        uint8_t Unk3;   /* +3 */
    };
    static_assert(sizeof(Cell) == 4, "TerrainPasses::Cell size");
    static_assert(offsetof(Cell, Height) == 0, "TerrainPasses::Cell::Height");
    static_assert(offsetof(Cell, Kind) == 1, "TerrainPasses::Cell::Kind");
    static_assert(offsetof(Cell, Unk3) == 3, "TerrainPasses::Cell::Unk3");

    /* the generator's random state: the LCG state (+0) and the number of draws (+4) */
    struct RandomState {
        uint32_t State; /* +0 */
        uint32_t Calls; /* +4 */
    };
    static_assert(sizeof(RandomState) == 8, "TerrainPasses::RandomState size");
    static_assert(offsetof(RandomState, State) == 0, "TerrainPasses::RandomState::State");
    static_assert(offsetof(RandomState, Calls) == 4, "TerrainPasses::RandomState::Calls");

    /* ---- the globals: references, so every use reads the current value as the original does ---- */
    static int &MapSide() { return *reinterpret_cast<int *>(0x1A809034u); }
    static void *&MapObject() { return *reinterpret_cast<void **>(0x1A809058u); }
    static Cell *&PrimaryGrid() { return *reinterpret_cast<Cell **>(0x1A80905Cu); }
    static Cell *&SecondaryGrid() { return *reinterpret_cast<Cell **>(0x1A809060u); }
    static uint8_t &HeightThreshold() { return *reinterpret_cast<uint8_t *>(0x1A809020u); }
    static RandomState *&Random() { return *reinterpret_cast<RandomState **>(0x1A80907Cu); }

    /* the side length the size pass uses: vtable slot 3 of the map object (thiscall, no arguments) */
    static int SideFromMapObject();

    /* 0x1A8059E0: returns 5 (cdecl, ret 0) */
    static unsigned GetRandomMapGeneratorInterfaceVersion();
    /* 0x1A8059F0 (cdecl, ret 0): for the cells of kind fromKind inside the grid, sets the kind to toKind when a cell next to them
     * (left, right, up, down, down-right or up-left) is of kind nearKind. */
    static void ConvertEdgeKind(unsigned fromKind, unsigned nearKind, unsigned toKind);
    /* 0x1A805AF0 (cdecl, ret 0): the same test with one random step (1..4) per matching cell; the cells of the random line
     * behind the test are set to toKind when they are fromKind. */
    static void ExpandKindRandomly(unsigned fromKind, unsigned nearKind, unsigned toKind);
    /* 0x1A805DB0 (cdecl, ret 0): sets every cell of the inner grid (1 .. side-2) whose kind is fromKind to toKind */
    static void ReplaceKindInside(unsigned fromKind, unsigned toKind);
    /* 0x1A805E10 (cdecl, ret 0): mirrors the upper triangle of both grids from the lower one */
    static void TransposeGridsAboveDiagonal();
    /* 0x1A805E70 (cdecl, ret 0): mirrors both grids on the anti-diagonal */
    static void MirrorGridsAntiDiagonal();
    /* 0x1A805EF0 (cdecl, ret 0): height smoothing over the inner grid with the threshold; flips kind 0x20 / 0x80 */
    static void SmoothHeights();

private:
    /* one draw of the generator's LCG: returns (state >> 16) & 3, plus one */
    static unsigned NextRandomStep();
    /* the threshold part of SmoothHeights for the cell at index: kind 0x20 becomes 0x80 above the threshold (and the secondary cell's
     * byte 3 is cleared), 0x80 becomes 0x20 below it */
    static void ApplyThresholdFlag(int index);
};

} /* namespace mapgenerator */
} /* namespace engine */

/* ---- the thunks: each keeps the calling convention and the ret N of its original entry (used by the hook table) ---- */
unsigned CC_CDECL MapGenHook_TerrainPasses_GetRandomMapGeneratorInterfaceVersion();
void CC_CDECL MapGenHook_TerrainPasses_ConvertEdgeKind(unsigned fromKind, unsigned nearKind, unsigned toKind);
void CC_CDECL MapGenHook_TerrainPasses_ExpandKindRandomly(unsigned fromKind, unsigned nearKind, unsigned toKind);
void CC_CDECL MapGenHook_TerrainPasses_ReplaceKindInside(unsigned fromKind, unsigned toKind);
void CC_CDECL MapGenHook_TerrainPasses_TransposeGridsAboveDiagonal();
void CC_CDECL MapGenHook_TerrainPasses_MirrorGridsAntiDiagonal();
void CC_CDECL MapGenHook_TerrainPasses_SmoothHeights();

#endif

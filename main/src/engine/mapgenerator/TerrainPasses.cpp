/*
 * TerrainPasses.cpp - the terrain passes of MapGenerator.dll over the global grids (engine::mapgenerator::TerrainPasses).
 * Every loop keeps the order, the bounds and the index arithmetic of the listing; the random draw happens at the same point.
 * Listing references are the original addresses in MapGenerator.dll.
 */
#include "engine/mapgenerator/TerrainPasses.hpp"

namespace {

using engine::mapgenerator::TerrainPasses;

/* the lower and the higher of two height bytes (unsigned byte compares, as the listing) */
uint8_t LowerHeight(uint8_t first, uint8_t second) { return first < second ? first : second; }
uint8_t HigherHeight(uint8_t first, uint8_t second) { return first > second ? first : second; }

/* the write of a kind when the cell has the kind to replace (the kind compare is on the zero-extended byte) */
void ReplaceKindOfCell(TerrainPasses::Cell *cell, unsigned fromKind, uint8_t toKind)
{
    if (static_cast<unsigned>(cell->Kind) == fromKind) {
        cell->Kind = static_cast<engine::CellKind>(toKind);
    }
}

} /* namespace */

namespace engine {
namespace mapgenerator {

int TerrainPasses::SideFromMapObject()
{
    void *obj = MapObject();
    return ((int(CC_THISCALL *)(void *))VFUNC(obj, 3))(obj);
}

unsigned TerrainPasses::NextRandomStep()
{
    /* one draw of the LCG (0x1A805AF0 reads and writes the state at 0x1A80907C): state = state * 0x6C078965 + 1; calls++;
     * the step is ((state >> 16) & 3) + 1 */
    RandomState *random = Random();
    const uint32_t state = random->State * 0x6C078965u + 1u;
    random->State = state;
    random->Calls = random->Calls + 1u;
    return ((state >> 16) & 3u) + 1u;
}

/* 0x1A8059E0: mov eax,5 / ret */
unsigned TerrainPasses::GetRandomMapGeneratorInterfaceVersion()
{
    return 5u;
}

/* 0x1A8059F0 (cdecl, ret 0, 242 bytes). The listing: sub esp,8; ecx = [0x1A809058]; eax = [ecx]; call [eax+0xc]; edx = eax - 1;
 * loop x = 1 .. edx-1 (ecx), y = 1 .. edx-1 (eax); the cell at W*y + x (W = [0x1A809034], grid = [0x1A80905C], 4-byte cells):
 * when byte 1 (the kind) is the first argument, and the neighbours are tested in this order: right (x+1,y), left (x-1,y), up (x,y-1),
 * down (x,y+1), down-right (x+1,y+1), up-left (x-1,y-1); the first neighbour of the second argument sets byte 1 to the third argument. */
void TerrainPasses::ConvertEdgeKind(unsigned fromKind, unsigned nearKind, unsigned toKind)
{
    const int bound = SideFromMapObject() - 1;
    if (bound <= 1) {
        return;
    }
    const uint8_t newKind = static_cast<uint8_t>(toKind);
    for (int x = 1; x < bound; ++x) {
        for (int y = 1; y < bound; ++y) {
            const int side = MapSide();
            Cell *cell = &PrimaryGrid()[side * y + x];
            if (static_cast<unsigned>(cell->Kind) != fromKind) {
                continue;
            }
            if (static_cast<unsigned>(cell[1].Kind) == nearKind                 /* right */
                || static_cast<unsigned>(cell[-1].Kind) == nearKind             /* left */
                || static_cast<unsigned>(cell[-side].Kind) == nearKind          /* up */
                || static_cast<unsigned>(cell[side].Kind) == nearKind           /* down */
                || static_cast<unsigned>(cell[side + 1].Kind) == nearKind       /* down-right */
                || static_cast<unsigned>(cell[-side - 1].Kind) == nearKind) {   /* up-left */
                cell->Kind = static_cast<engine::CellKind>(newKind);
            }
        }
    }
}

/* 0x1A805AF0 (cdecl, ret 0, 698 bytes). Loop x = 4 .. W-5, y = 4 .. W-5 (cell W*y + x). For a cell of kind fromKind one draw
 * r = 1..4 is made (the draw is the same for all six tests below). Each test checks one neighbour for nearKind and, when it matches,
 * sets the cells of the test's line for k = 0 .. r-1 to toKind where they are fromKind:
 *   1. right (x+1,y)     -> (x-k, y)        2. left (x-1,y)      -> (x+k, y)
 *   3. up (x,y-1)        -> (x, y+k)        4. down (x,y+1)      -> (x, y-k)
 *   5. down-right (x+1,y+1) -> (x-k, y-k)   6. up-left (x-1,y-1)  -> (x+k, y+k)
 * The tests run in this order, and each one reads the cells the earlier ones may have changed. */
void TerrainPasses::ExpandKindRandomly(unsigned fromKind, unsigned nearKind, unsigned toKind)
{
    const int bound = MapSide() - 4;
    if (bound <= 4) {
        return;
    }
    const uint8_t newKind = static_cast<uint8_t>(toKind);
    for (int x = 4; x < bound; ++x) {
        for (int y = 4; y < bound; ++y) {
            const int side = MapSide();
            Cell *cell = &PrimaryGrid()[side * y + x];
            if (static_cast<unsigned>(cell->Kind) != fromKind) {
                continue;
            }
            const int steps = static_cast<int>(NextRandomStep());

            if (static_cast<unsigned>(cell[1].Kind) == nearKind) {
                for (int k = 0; k < steps; ++k) {
                    ReplaceKindOfCell(cell - k, fromKind, newKind);
                }
            }
            if (static_cast<unsigned>(cell[-1].Kind) == nearKind) {
                for (int k = 0; k < steps; ++k) {
                    ReplaceKindOfCell(cell + k, fromKind, newKind);
                }
            }
            if (static_cast<unsigned>(cell[-side].Kind) == nearKind) {
                for (int k = 0; k < steps; ++k) {
                    ReplaceKindOfCell(cell + side * k, fromKind, newKind);
                }
            }
            if (static_cast<unsigned>(cell[side].Kind) == nearKind) {
                for (int k = 0; k < steps; ++k) {
                    ReplaceKindOfCell(cell - side * k, fromKind, newKind);
                }
            }
            if (static_cast<unsigned>(cell[side + 1].Kind) == nearKind) {
                for (int k = 0; k < steps; ++k) {
                    ReplaceKindOfCell(cell - k * (side + 1), fromKind, newKind);
                }
            }
            if (static_cast<unsigned>(cell[-side - 1].Kind) == nearKind) {
                for (int k = 0; k < steps; ++k) {
                    ReplaceKindOfCell(cell + k * (side + 1), fromKind, newKind);
                }
            }
        }
    }
}

/* 0x1A805DB0 (cdecl, ret 0, 93 bytes): loop i = 1 .. W-2 (edi), j = 1 .. W-2 (ecx), cell W*j + i; the kind byte is set to the
 * low byte of the second argument when it equals the first argument (dword compare). */
void TerrainPasses::ReplaceKindInside(unsigned fromKind, unsigned toKind)
{
    const uint8_t newKind = static_cast<uint8_t>(toKind);
    for (int i = 1; i < MapSide() - 1; ++i) {
        for (int j = 1; j < MapSide() - 1; ++j) {
            ReplaceKindOfCell(&PrimaryGrid()[MapSide() * j + i], fromKind, newKind);
        }
    }
}

/* 0x1A805E10 (cdecl, ret 0, 93 bytes): for i = 0 .. W-1 and j = 0 .. i-1: grid[W*j + i] = grid[W*i + j], first for the primary grid,
 * then for the secondary grid (whole 4-byte cells). */
void TerrainPasses::TransposeGridsAboveDiagonal()
{
    for (int i = 0; i < MapSide(); ++i) {
        for (int j = 0; j < i; ++j) {
            PrimaryGrid()[MapSide() * j + i] = PrimaryGrid()[MapSide() * i + j];
            SecondaryGrid()[MapSide() * j + i] = SecondaryGrid()[MapSide() * i + j];
        }
    }
}

/* 0x1A805E70 (cdecl, ret 0, 113 bytes): for i = 0 .. W-1 and j = 0 .. W-2-i: grid[(W-j)*W - i - 1] = grid[W*i + j], for the primary
 * grid and then the secondary grid (whole 4-byte cells). */
void TerrainPasses::MirrorGridsAntiDiagonal()
{
    for (int i = 0; i < MapSide(); ++i) {
        for (int j = 0; j < MapSide() - 1 - i; ++j) {
            const int src = MapSide() * i + j;
            const int dst = (MapSide() - j) * MapSide() - i - 1;
            PrimaryGrid()[dst] = PrimaryGrid()[src];
            SecondaryGrid()[dst] = SecondaryGrid()[src];
        }
    }
}

/* 0x1A805EF0 (cdecl, ret 0, 393 bytes). Loop i = 1 .. W-1 (edi), j = 1 .. W-2 (eax); cur = W*i + j, up = W*(i-1) + j.
 *   pass 1: height(cur) = min(height(up-1), height(up)) + 5 when it is higher (height(cur) > lower + 5)
 *   pass 2: ApplyThresholdFlag(cur)
 *   pass 3: height(cur) = max(height(up-1), height(up)) - 7 when it is lower (height(cur) < higher - 7)
 *   pass 4: ApplyThresholdFlag(cur)
 * The heights are unsigned bytes, the comparisons are on the zero-extended values. */
void TerrainPasses::SmoothHeights()
{
    for (int i = 1; i < MapSide(); ++i) {
        for (int j = 1; j < MapSide() - 1; ++j) {
            const int side = MapSide();
            const int up = side * (i - 1) + j;
            const int cur = side * i + j;

            const uint8_t lower = LowerHeight(PrimaryGrid()[up - 1].Height, PrimaryGrid()[up].Height);
            if (PrimaryGrid()[cur].Height > lower + 5) {
                PrimaryGrid()[cur].Height = static_cast<uint8_t>(lower + 5);
            }
            ApplyThresholdFlag(cur);

            const uint8_t higher = HigherHeight(PrimaryGrid()[up - 1].Height, PrimaryGrid()[up].Height);
            if (PrimaryGrid()[cur].Height < higher - 7) {
                PrimaryGrid()[cur].Height = static_cast<uint8_t>(higher - 7);
            }
            ApplyThresholdFlag(cur);
        }
    }
}

/* the threshold flag of SmoothHeights, against the height threshold global */
void TerrainPasses::ApplyThresholdFlag(int index)
{
    Cell *cell = &PrimaryGrid()[index];
    if (cell->Height > HeightThreshold()) {
        if (cell->Kind == engine::CellKind::Rock) {
            cell->Kind = engine::CellKind::Snow;
            SecondaryGrid()[index].Unk3 = 0;
        }
    } else if (cell->Height < HeightThreshold()) {
        if (cell->Kind == engine::CellKind::Snow) {
            cell->Kind = engine::CellKind::Rock;
        }
    }
}

} /* namespace mapgenerator */
} /* namespace engine */

/* ---- the thunks ---- */
unsigned CC_CDECL MapGenHook_TerrainPasses_GetRandomMapGeneratorInterfaceVersion()
{
    return engine::mapgenerator::TerrainPasses::GetRandomMapGeneratorInterfaceVersion();
}

void CC_CDECL MapGenHook_TerrainPasses_ConvertEdgeKind(unsigned fromKind, unsigned nearKind, unsigned toKind)
{
    engine::mapgenerator::TerrainPasses::ConvertEdgeKind(fromKind, nearKind, toKind);
}

void CC_CDECL MapGenHook_TerrainPasses_ExpandKindRandomly(unsigned fromKind, unsigned nearKind, unsigned toKind)
{
    engine::mapgenerator::TerrainPasses::ExpandKindRandomly(fromKind, nearKind, toKind);
}

void CC_CDECL MapGenHook_TerrainPasses_ReplaceKindInside(unsigned fromKind, unsigned toKind)
{
    engine::mapgenerator::TerrainPasses::ReplaceKindInside(fromKind, toKind);
}

void CC_CDECL MapGenHook_TerrainPasses_TransposeGridsAboveDiagonal()
{
    engine::mapgenerator::TerrainPasses::TransposeGridsAboveDiagonal();
}

void CC_CDECL MapGenHook_TerrainPasses_MirrorGridsAntiDiagonal()
{
    engine::mapgenerator::TerrainPasses::MirrorGridsAntiDiagonal();
}

void CC_CDECL MapGenHook_TerrainPasses_SmoothHeights()
{
    engine::mapgenerator::TerrainPasses::SmoothHeights();
}

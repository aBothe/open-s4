/*
 * MapGenDiamond.hpp - the base of the rectangle/diamond walkers of MapGenerator.dll (vtable 0x1A808078, constructor
 * 0x1A801630). The rectangle is X0..X1 by Y0..Y1; its four edge midpoints form a diamond that DrawEdges walks along.
 * Names are guesses from the listings. Layout: +0 vtable, +4 PaintValue (argument 5), +8 RectHeight (argument 6),
 * +0xC Side (argument 7, the side of the square grid), +0x10..+0x1C the rectangle, +0x20 Grid (a WordGrid),
 * +0x24/+0x28 the origin subtracted from the coordinates before Grid is accessed.
 *
 * Virtual slots of 0x1A808078: 0 = Flood (0x1A801A40), 1 = MarkCell (0x1A801C60), 2 = pure call (no implementation).
 * The derived classes replace the slots; DrawEdges dispatches through the object's own vtable.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENDIAMOND_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENDIAMOND_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/mapgenerator/WordGrid.hpp"

namespace engine {
namespace mapgenerator {

class MapGenDiamond {
public:
    /* 0x1A801630 (thiscall, ret 0x20): sets the vtable and the grid, clears the grid (WordGrid::Clear on grid), then places
     * the rectangle: each side is either its argument or a random point (see the .cpp). Returns this. */
    MapGenDiamond *Construct(int32_t left, int32_t top, int32_t right, int32_t bottom,
                             int32_t paintValue, int32_t margin, int32_t side, WordGrid *grid);

    /* 0x1A801620 (thiscall, plain ret; returns this in eax): stores the vtable 0x1A808078 and nothing else. Guessed to be
     * the base constructor that a derived constructor runs before it sets its own fields (the listing has no other store). */
    MapGenDiamond *SetVTableOnly();

    /* 0x1A801C60 (thiscall, ret 8; vtable slot 1): Grid->Set(x - OriginX, y - OriginY, 1) */
    void MarkCell(int32_t x, int32_t y);

    /* 0x1A8017E0 (thiscall, ret 0): walks the four diamond edges (MarkCell along each, via the vtable), then calls the
     * vtable slot 0 (Flood) from the centre of the rectangle. Returns at once when the rectangle is under 14 wide or high. */
    void DrawEdges();

    /* 0x1A801A40 (thiscall, ret 8; vtable slot 0): breadth-first flood from (x, y) over the 512-entry ring queue on the stack.
     * The start cell is passed to vtable slot 2 (Bump / MarkCell of the derived class) at once. Each of the six
     * neighbour steps (cur-Side-1, cur-Side, cur-1, cur+1, cur+Side, cur+Side+1; rejected when below 0 or at/above the
     * cell count) is entered as cell 0 when it is rejected, and is queued and passed to slot 2 when Grid->Get is zero. */
    void Flood(int32_t x, int32_t y);

    /* the vtable slot number of MarkCell and Flood (the object's own vtable is read on each call) */
    static const unsigned kSlotFlood = 0;
    static const unsigned kSlotMarkCell = 1;

    void *vtable;       /* +0x00: 0x1A808078 */
    int32_t PaintValue;  /* +0x04: what the shape paints: a CellKind on the map (its group in E), a colour word in D */
    int32_t RectHeight; /* +0x08: the margin argument (the rectangle is clamped to it); the name is a guess */
    int32_t Side;       /* +0x0C */
    int32_t X0;         /* +0x10 */
    int32_t Y0;         /* +0x14 */
    int32_t X1;         /* +0x18 */
    int32_t Y1;         /* +0x1C */
    WordGrid *Grid;     /* +0x20 */
    int32_t OriginX;    /* +0x24 */
    int32_t OriginY;    /* +0x28 */
};

static_assert(offsetof(MapGenDiamond, vtable) == 0x00, "MapGenDiamond::vtable");
static_assert(offsetof(MapGenDiamond, PaintValue) == 0x04, "MapGenDiamond::PaintValue");
static_assert(offsetof(MapGenDiamond, RectHeight) == 0x08, "MapGenDiamond::RectHeight");
static_assert(offsetof(MapGenDiamond, Side) == 0x0C, "MapGenDiamond::Side");
static_assert(offsetof(MapGenDiamond, X0) == 0x10, "MapGenDiamond::X0");
static_assert(offsetof(MapGenDiamond, Y0) == 0x14, "MapGenDiamond::Y0");
static_assert(offsetof(MapGenDiamond, X1) == 0x18, "MapGenDiamond::X1");
static_assert(offsetof(MapGenDiamond, Y1) == 0x1C, "MapGenDiamond::Y1");
static_assert(offsetof(MapGenDiamond, Grid) == 0x20, "MapGenDiamond::Grid");
static_assert(offsetof(MapGenDiamond, OriginX) == 0x24, "MapGenDiamond::OriginX");
static_assert(offsetof(MapGenDiamond, OriginY) == 0x28, "MapGenDiamond::OriginY");
static_assert(sizeof(MapGenDiamond) == 0x2C, "MapGenDiamond size");

} /* namespace mapgenerator */
} /* namespace engine */

/* hook thunks (the replacements installed at the original entries) */
engine::mapgenerator::MapGenDiamond *CC_THISCALL MapGenHook_MapGenDiamond_Construct(engine::mapgenerator::MapGenDiamond *self,
    int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t paintValue, int32_t margin, int32_t side, engine::mapgenerator::WordGrid *grid);
void CC_THISCALL MapGenHook_MapGenDiamond_MarkCell(engine::mapgenerator::MapGenDiamond *self, int32_t x, int32_t y);
void CC_THISCALL MapGenHook_MapGenDiamond_DrawEdges(engine::mapgenerator::MapGenDiamond *self);
void CC_THISCALL MapGenHook_MapGenDiamond_Flood(engine::mapgenerator::MapGenDiamond *self, int32_t x, int32_t y);
engine::mapgenerator::MapGenDiamond *CC_THISCALL MapGenHook_MapGenDiamond_SetVTableOnly(engine::mapgenerator::MapGenDiamond *self);

#endif

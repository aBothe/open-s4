/*
 * WordGrid.hpp - engine::mapgenerator::WordGrid (MapGenerator.dll): a grid of 16-bit cells, Width x Height.
 * Layout: +0 Data (operator new block of Width*Height*2 bytes), +4 Width, +8 Height. 12 bytes.
 * Functions: 0x1A801C90 Construct, 0x1A801CC0 Free, 0x1A801CD0 Get, 0x1A801D10 Set, 0x1A801D50 Clear.
 */
#ifndef S4R_MAPGENERATOR_WORDGRID_HPP
#define S4R_MAPGENERATOR_WORDGRID_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace mapgenerator {

class WordGrid {
public:
    uint16_t *Data;   /* +0 */
    int       Width;  /* +4 */
    int       Height; /* +8 */

    /* 0x1A801C90 (thiscall, ret 4): square grid of size x size cells; the block is NOT cleared; returns this */
    WordGrid *Construct(int size);
    /* 0x1A801CC0 (thiscall, plain ret): releases Data */
    void Free();
    /* 0x1A801CD0 (thiscall, ret 8): cell (x, y) as a word, 0 when x or y is outside 0..Width-1 / 0..Height-1 */
    uint16_t Get(int x, int y) const;
    /* 0x1A801D10 (thiscall, ret 0xC): stores v at (x, y); nothing happens outside the grid */
    void Set(int x, int y, uint16_t v);
    /* 0x1A801D50 (thiscall, plain ret): zero fills Width*Height*2 bytes */
    void Clear();
};

static_assert(offsetof(WordGrid, Data) == 0x0, "WordGrid::Data");
static_assert(offsetof(WordGrid, Width) == 0x4, "WordGrid::Width");
static_assert(offsetof(WordGrid, Height) == 0x8, "WordGrid::Height");
static_assert(sizeof(WordGrid) == 0xC, "WordGrid size");

} // namespace mapgenerator
} // namespace engine

/* hook thunks (the replacements installed at the original entries) */
engine::mapgenerator::WordGrid *CC_THISCALL MapGenHook_WordGrid_Construct(engine::mapgenerator::WordGrid *self, int size);
void CC_THISCALL MapGenHook_WordGrid_Free(engine::mapgenerator::WordGrid *self);
uint16_t CC_THISCALL MapGenHook_WordGrid_Get(engine::mapgenerator::WordGrid *self, int x, int y);
void CC_THISCALL MapGenHook_WordGrid_Set(engine::mapgenerator::WordGrid *self, int x, int y, uint16_t v);
void CC_THISCALL MapGenHook_WordGrid_Clear(engine::mapgenerator::WordGrid *self);

#endif

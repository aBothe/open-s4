/*
 * game/movement/ship/CShipCoastMap.cpp - the border routines of the ship coast map (CShipCoastMap, see CShipCoastMap.hpp):
 * 0x526710 (cdecl: buffer, row; ret 0) and 0x526750 (cdecl: buffer, start; ret 0). Both work on the temporary byte
 * buffer of the map initializer 0x526790 (not yet rebuilt), with the row length s = W + 4 (W = the row width at 0x6829A8).
 *
 * Each byte they visit becomes 0xC5 when its low bit is set and 0xC2 otherwise (the listing: 0xC2 + 3 when the bit is set).
 * 0x526710 visits the s cells of one row (start index row * s); 0x526750 visits the s cells of one column (start, then
 * step s, s cells). Argument order checked against the call sites in 0x526790: "push 2; push esi" gives (buffer, row 2),
 * "push edi; push esi" gives (buffer, start edi).
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/map/Landscape.hpp"
#include "game/map/MapCell.hpp"
#include "game/movement/ship/CShipCoastMap.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/map/CellIndex.hpp"
#include "game/map/NeighbourStrides.hpp"
#include "engine/CellKind.hpp"

namespace game {
namespace movement {
namespace ship {

/* the byte of one visited cell: 0xC5 when its low bit is set, else 0xC2 (0x526720 / 0x52676E) */
static uint8_t CoastByte(uint8_t old)
{
    return (uint8_t)(0xC2 + ((old & 1) ? 3 : 0));
}

/* 0x526710 (cdecl, buffer and row; ret 0): the s cells of the row (row * s) */
void CShipCoastMap::FillRow(uint8_t *buffer, int row)
{
    int s = game::map::Landscape::Get().Size() + 4;
    int first = s * row;
    int last = first + s - 1;
    for (int c = first; c <= last; c++)
        buffer[c] = CoastByte(buffer[c]);
}

/* 0x526750 (cdecl, buffer and start; ret 0): the s cells of a column, from start with step s */
void CShipCoastMap::FillColumn(uint8_t *buffer, int start)
{
    int s = game::map::Landscape::Get().Size() + 4;
    int last = start + (s - 1) * s;
    for (int c = start; c <= last; c += s)
        buffer[c] = CoastByte(buffer[c]);
}

/* 0x526790 (cdecl, no arguments; ret 0): the map initializer. Builds the coast map in a temporary buffer of s * s bytes
   (s = W + 4) and writes the ship word of each interior cell (c = row * W + column) into the array at 0xA094C8.
   Passes, as in the listing:
     1. the spiral offsets (61 entries, dy * s + dx) from the table at 0x5F8130; the first two and the last two rows and
        the first and last two columns of the buffer are set to 0x81 (the border);
     2. each interior cell gets 0x81 or 0xC5 (water, kind <= 8: bit 1 of the flags at 0x681CF0 chooses 0xC5) or 0x42 or 0xC2
        (land, kind above 8: bit 0 chooses 0xC2);
     3. the cells whose byte has no bit of 0x0E get 0x48 when one of the 18 nearer neighbours has a bit of 0x06;
     4. the same with mask 0x0E and value 0x50;
     5. the rings: rows 2, 3, W and W + 1 and columns 2, 3, W and W + 1 (FillRow and FillColumn);
     6. the ship word of each cell whose byte has bit 0 set: 0xC100 (default), 0xC000 when bit 6 is clear, 0xC300 when
        bit 2 is set, 0xC500 when bit 6 is set, bits 3 or 4 are set and no neighbour (60 offsets) has bit 6 or 7 set,
        else 0xC100. */
void CShipCoastMap::Build()
{
    const int W = game::map::Landscape::Get().Size();
    const int s = W + 4;
    int off[61];
    for (int k = 0; k < 61; k++) {
        int dx = game::map::NeighbourStrides::RingSteps()[k].dx;
        int dy = game::map::NeighbourStrides::RingSteps()[k].dy;
        off[k] = dy * s + dx;
    }
    const int n = s * s;
    uint8_t *buf = (uint8_t *)game_new((size_t)n);

    /* 1. border: the first and last two rows, then the first and last two columns of every row */
    memset(buf, 0x81, (size_t)(2 * s));
    memset(buf + (s - 2) * s, 0x81, (size_t)(2 * s));
    for (int R = 0; R <= n - 1; R += s) {
        buf[R] = 0x81;
        buf[R + 1] = 0x81;
        buf[R + s - 2] = 0x81;
        buf[R + s - 1] = 0x81;
    }

    uint8_t *flags = game::map::Landscape::Get().CellFlags();
    const game::map::Landscape land = game::map::Landscape::Get();     /* the cell records: the kind is the byte at +1 (MapCell::kind) */

    /* 2. the interior: kind and flags of each cell */
    for (int r = 0; r < W; r++) {
        for (int k = 0; k < W; k++) {
            int c = r * W + k;
            int B = (r + 2) * s + (k + 2);
            uint8_t v;
            if (engine::IsLandKind(land.At(game::map::CellIndex((uint32_t)c)).kind))
                v = (flags[c] & 1) ? 0xC2 : 0x42;
            else
                v = (flags[c] & 2) ? 0xC5 : 0x81;
            buf[B] = v;
        }
    }

    /* 3. and 4.: the neighbourhood marks (mask 0x0E: value 0x50; mask 0x0E for the 0x06 test: value 0x48) */
    for (int pass = 0; pass < 2; pass++) {
        const uint8_t testMask = pass == 0 ? 0x06 : 0x0E;
        const uint8_t value = pass == 0 ? 0x48 : 0x50;
        for (int r = 0; r < W; r++) {
            for (int k = 0; k < W; k++) {
                int B = (r + 2) * s + (k + 2);
                uint8_t cl = buf[B];
                if ((cl & 0x0E) != 0)
                    continue;
                for (int i = 1; i <= 18; i++) {
                    if ((buf[B + off[i]] & testMask) != 0) {
                        buf[B] = (uint8_t)(cl | value);
                        break;
                    }
                }
            }
        }
    }

    /* 5. the rings: rows, then columns (the listing's order) */
    CShipCoastMap::FillRow(buf, 2);
    CShipCoastMap::FillRow(buf, 3);
    CShipCoastMap::FillRow(buf, W);
    CShipCoastMap::FillRow(buf, W + 1);
    CShipCoastMap::FillColumn(buf, 2);
    CShipCoastMap::FillColumn(buf, 3);
    CShipCoastMap::FillColumn(buf, W);
    CShipCoastMap::FillColumn(buf, W + 1);

    /* 6. the ship words of the interior cells */
    uint16_t *shipWord = game::map::Landscape::Get().ShipWords();
    for (int r = 0; r < W; r++) {
        for (int k = 0; k < W; k++) {
            int c = r * W + k;
            int B = (r + 2) * s + (k + 2);
            uint8_t al = buf[B];
            if ((al & 1) == 0)
                continue;
            uint32_t word = 0xC100;
            if ((al & 0x40) != 0) {
                if ((al & 4) != 0) {
                    word = 0xC300;
                } else if ((al & 0x18) != 0) {
                    uint32_t w = 0xFF;
                    for (int i = 1; i <= 60; i++)
                        w &= buf[B + off[i]];
                    word = ((w & 0xC0) == 0) ? 0xC500 : 0xC100;
                }
            } else {
                word = 0xC000;
            }
            shipWord[c] = (uint16_t)word;
        }
    }
    game_delete(buf);
}

}
}
}

void CC_CDECL S4R_ShipCoastMap_FillRow(uint8_t *buffer, int row) { game::movement::ship::CShipCoastMap::FillRow(buffer, row); }
void CC_CDECL S4R_ShipCoastMap_FillColumn(uint8_t *buffer, int start) { game::movement::ship::CShipCoastMap::FillColumn(buffer, start); }
void CC_CDECL S4R_ShipCoastMap_Build() { game::movement::ship::CShipCoastMap::Build(); }

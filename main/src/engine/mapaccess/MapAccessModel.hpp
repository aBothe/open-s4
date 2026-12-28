/*
 * MapAccessModel.hpp - engine::mapaccess::MapAccessModel, the 12-byte symbol model at +0x08 of MapAccessCompressor (MapAccess.dll,
 * image base 0x19C00000). The name is a guess from the layout and the functions that use it.
 *   +0x00 counts:  274 signed 16-bit counts (0x224 bytes), allocated by AllocateCounts; Rescale halves them
 *   +0x04 limit:   0x1000 after Construct (guess: the total at which the model is rescaled; its reader is not rebuilt)
 *   +0x08 symbols: 274 dwords (0x448 bytes) copied from the table at 0x19C09060 by Construct; Rescale writes
 *                  (symbol index in the low word, count in the high word) into them and sorts them
 * Rebuilt: 0x19C047F0 (Construct), 0x19C04690 (AllocateCounts), 0x19C046C0 (FreeCounts), 0x19C04860 (Destruct),
 * 0x19C046D0 (SortSymbols), 0x19C04790 (Rescale) and 0x19C048B0 (BuildCodeTable). Not rebuilt: the model update's callers
 * 0x19C04BB0 (WriteBlockHeader, hooked in the encoder) and 0x19C04CE0 (EmitLiterals, hooked in the encoder). The constructor's SEH frame and the destructor's frame are not reproduced: no exception
 * passes through them in the game (operator new returns null).
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPACCESSMODEL_HPP
#define S4R_ENGINE_MAPACCESS_MAPACCESSMODEL_HPP

#include "msvc6.h"

namespace engine {
namespace mapaccess {

class MapAccessModel {
public:
    /* the symbols of the model (the listing's 0x112) */
    static constexpr unsigned kSymbolCount = 274;
    /* the counts block: 274 words (0x224 bytes) */
    static constexpr unsigned kCountBytes = 0x224;
    /* the symbols block: 274 dwords (0x448 bytes) */
    static constexpr unsigned kSymbolBytes = 0x448;
    /* the value of limit after construction */
    static constexpr uint32_t kInitialLimit = 0x1000;

    uint16_t *counts;      /* +0x00 */
    uint32_t  limit;       /* +0x04 */
    uint32_t *symbols;     /* +0x08 */

    /* 0x19C047F0 (thiscall, no arguments; ret 0; returns this): AllocateCounts, limit = 0x1000, symbols = a new block filled
       with the 274 dwords of the table at 0x19C09060 */
    MapAccessModel *Construct();

    /* 0x19C04690 (thiscall, no arguments; ret 0; returns this): counts = a new 0x224-byte block, zeroed */
    MapAccessModel *AllocateCounts();

    /* 0x19C046C0 (thiscall, no arguments; ret 0): operator delete of counts */
    void FreeCounts();

    /* 0x19C04860 (thiscall, no arguments; ret 0): operator delete of symbols, then FreeCounts */
    void Destruct();

    /* 0x19C046D0 (cdecl, two arguments: base, count; ret 0). A Shell sort of the dwords base[1..count] (1-based, base = the
       array minus one dword). The key of a dword is its high word (the count, signed), then its low word (the symbol, signed).
       The gaps are 40, 13, 4, 1 (gap = gap / 3) */
    static void SortSymbols(uint32_t *base, int32_t count);

    /* 0x19C04790 (thiscall, one argument out; ret 4; returns the sum of the counts): writes out[i] = (i, count i) for the 274
       symbols, halves every count (arithmetic shift), then SortSymbols(out - 1, 274). The sum is taken before the halving */
    int32_t Rescale(uint32_t *out);

    /* 0x19C048B0 (thiscall, one argument: lengths, the 16 code lengths written out; ret 4). Rescale, then the 16 code lengths
       of the symbols by their counts, and the code of every symbol into symbols (length + 4 in the low word, the code in the
       high word). Defined in MapAccessModel_BuildCodeTable.cpp. */
    void BuildCodeTable(int32_t *lengths);
};

static_assert(sizeof(MapAccessModel) == 12, "MapAccessModel is 12 bytes");
static_assert(offsetof(MapAccessModel, counts) == 0x00, "MapAccessModel::counts");
static_assert(offsetof(MapAccessModel, limit) == 0x04, "MapAccessModel::limit");
static_assert(offsetof(MapAccessModel, symbols) == 0x08, "MapAccessModel::symbols");

/* hook entry points (original addresses in the comments) */
MapAccessModel *CC_THISCALL S4R_MapAccessModel_Construct(MapAccessModel *self);                /* 0x19C047F0 (thiscall, ret 0) */
MapAccessModel *CC_THISCALL S4R_MapAccessModel_AllocateCounts(MapAccessModel *self);          /* 0x19C04690 (thiscall, ret 0) */
void CC_THISCALL S4R_MapAccessModel_FreeCounts(MapAccessModel *self);                         /* 0x19C046C0 (thiscall, ret 0) */
void CC_THISCALL S4R_MapAccessModel_Destruct(MapAccessModel *self);                           /* 0x19C04860 (thiscall, ret 0) */
void CC_CDECL S4R_MapAccessModel_SortSymbols(uint32_t *base, int32_t count);                  /* 0x19C046D0 (cdecl, ret 0) */
int32_t CC_THISCALL S4R_MapAccessModel_Rescale(MapAccessModel *self, uint32_t *out);         /* 0x19C04790 (thiscall, ret 4) */
void CC_THISCALL S4R_MapAccessModel_BuildCodeTable(MapAccessModel *self, int32_t *lengths);  /* 0x19C048B0 (thiscall, ret 4) */

} /* namespace mapaccess */
} /* namespace engine */

#endif

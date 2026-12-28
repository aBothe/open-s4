/*
 * MapAccessModel.cpp - the symbol model of MapAccess.dll (engine::mapaccess::MapAccessModel): construction, the two blocks,
 * the Shell sort of the symbols and the rescale. Listings: 0x19C047F0, 0x19C04690, 0x19C046C0, 0x19C04860, 0x19C046D0, 0x19C04790.
 */
#include "msvc6.h"
#include "engine/mapaccess/MapAccessMemory.hpp"
#include "engine/mapaccess/MapAccessModel.hpp"

namespace engine {
namespace mapaccess {

/* 0x19C04690 (thiscall, ret 0; returns this): counts = operator new(0x224), zeroed (0x89 dwords; the pointer is stored before the fill) */
MapAccessModel *MapAccessModel::AllocateCounts()
{
    counts = static_cast<uint16_t *>(AllocateOperatorNew(kCountBytes));
    __builtin_memset(counts, 0, kCountBytes);
    return this;
}

/* 0x19C047F0 (thiscall, ret 0; returns this): AllocateCounts, limit = 0x1000, symbols = operator new(0x448) with the 0x112 dwords
   of the table at 0x19C09060 */
MapAccessModel *MapAccessModel::Construct()
{
    AllocateCounts();
    limit = kInitialLimit;
    symbols = static_cast<uint32_t *>(AllocateOperatorNew(kSymbolBytes));
    for (unsigned index = 0; index < kSymbolCount; index++)
        symbols[index] = GAME_VAR(uint32_t, 0x19C09060 + 4 * index);
    return this;
}

/* 0x19C046C0 (thiscall, ret 0): operator delete of counts */
void MapAccessModel::FreeCounts()
{
    FreeOperatorDelete(counts);
}

/* 0x19C04860 (thiscall, ret 0): operator delete of symbols, then FreeCounts */
void MapAccessModel::Destruct()
{
    FreeOperatorDelete(symbols);
    FreeCounts();
}

/* 0x19C046D0 (cdecl, two arguments: base, count; ret 0). The listing: gap = 0x28; for k = gap + 1 .. count (1-based, the
   dword at base[k]): value = base[k], j = k; while the dword before the hole (base[j - gap]) sorts after value, it moves to
   base[j] and j -= gap (the loop runs while j > gap). Then base[j] = value. gap = gap / 3 (signed), repeated while gap > 0. */
void MapAccessModel::SortSymbols(uint32_t *base, int32_t count)
{
    int32_t gap = 0x28;
    do {
        for (int32_t k = gap + 1; k <= count; k++) {
            const uint32_t value = base[k];
            /* the key: the count (high word, signed), then the symbol (low word, signed) */
            const int32_t valueCount = static_cast<int16_t>(value >> 16);
            const int32_t valueSymbol = static_cast<int16_t>(value & 0xFFFF);
            int32_t j = k;
            for (;;) {
                const uint32_t previous = base[j - gap];
                int32_t difference = static_cast<int16_t>(previous >> 16) - valueCount;
                if (difference == 0)
                    difference = static_cast<int16_t>(previous & 0xFFFF) - valueSymbol;
                if (difference >= 0)
                    break;
                base[j] = previous;
                j -= gap;
                if (j <= gap)
                    break;
            }
            base[j] = value;
        }
        gap = gap / 3;
    } while (gap > 0);
}

/* 0x19C04790 (thiscall, one argument out; ret 4; returns the sum of the counts). The listing: word 0 of out is zero, then for
   i = 0 .. 273 (out is a dword array): word 2i = i, word 2i+1 = counts[i] (before the halving), sum += counts[i] (signed),
   counts[i] = counts[i] >> 1 (arithmetic). Then SortSymbols(out - 1, 274). */
int32_t MapAccessModel::Rescale(uint32_t *out)
{
    int32_t sum = 0;
    uint16_t *words = reinterpret_cast<uint16_t *>(out);
    for (unsigned index = 0; index < kSymbolCount; index++) {
        const int16_t count = static_cast<int16_t>(counts[index]);
        words[2 * index] = static_cast<uint16_t>(index);
        words[2 * index + 1] = counts[index];
        sum += count;
        counts[index] = static_cast<uint16_t>(count >> 1);
    }
    SortSymbols(out - 1, static_cast<int32_t>(kSymbolCount));
    return sum;
}

/* hook entry points */

/* 0x19C047F0: MapAccessModel::Construct (thiscall, ret 0; returns this) */
MapAccessModel *CC_THISCALL S4R_MapAccessModel_Construct(MapAccessModel *self)
{
    MapAccessModel *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19C04690: MapAccessModel::AllocateCounts (thiscall, ret 0; returns this) */
MapAccessModel *CC_THISCALL S4R_MapAccessModel_AllocateCounts(MapAccessModel *self)
{
    MapAccessModel *result = self->AllocateCounts();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19C046C0: MapAccessModel::FreeCounts (thiscall, ret 0) */
void CC_THISCALL S4R_MapAccessModel_FreeCounts(MapAccessModel *self)
{
    self->FreeCounts();
    S4R_NO_TAIL_JUMP();
}

/* 0x19C04860: MapAccessModel::Destruct (thiscall, ret 0) */
void CC_THISCALL S4R_MapAccessModel_Destruct(MapAccessModel *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

/* 0x19C046D0: MapAccessModel::SortSymbols (cdecl, two arguments; ret 0) */
void CC_CDECL S4R_MapAccessModel_SortSymbols(uint32_t *base, int32_t count)
{
    MapAccessModel::SortSymbols(base, count);
    S4R_NO_TAIL_JUMP();
}

/* 0x19C04790: MapAccessModel::Rescale (thiscall, one argument; ret 4; returns the sum) */
int32_t CC_THISCALL S4R_MapAccessModel_Rescale(MapAccessModel *self, uint32_t *out)
{
    const int32_t sum = self->Rescale(out);
    S4R_NO_TAIL_JUMP();
    return sum;
}

} /* namespace mapaccess */
} /* namespace engine */

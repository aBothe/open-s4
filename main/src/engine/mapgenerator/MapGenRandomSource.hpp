/*
 * MapGenRandomSource.hpp - the random table of MapGenerator.dll: 8000 pairs of 16-bit values read in order, with a
 * position and a phase flag behind them (+0x7D00 position, +0x7D04 phase). The object is larger than this table alone.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENRANDOMSOURCE_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENRANDOMSOURCE_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine {
namespace mapgenerator {

class MapGenRandomSource {
public:
    /* one table entry: the low and the high 16-bit word of a 4-byte slot */
    struct Entry {
        int16_t low;  /* +0 */
        int16_t high; /* +2 */
    };

    static const unsigned kEntryCount = 0x7D00 / sizeof(Entry);

    /* 0x1A807C90: thiscall, ret 0. Sets position and phase to 0. */
    void Reset();
    /* 0x1A807CA0: thiscall, ret 0. Returns the next 16-bit value as a sign-extended int.
     * Phase 0 returns the low word of entry[position] and sets phase 1; phase 1 returns the high word,
     * clears phase and moves position on by one. */
    int32_t NextValue();

    /* 0x1A807A30: thiscall, ret 0, returns this. Resets the source, then fills the table with the 8000 entries of the
     * pairs (b, c) with c < b ordered by a distance; the loop variables live in the object (+0x7D08 .. +0x7D1C). */
    MapGenRandomSource *Build();

    /* 0x1A8075D0: cdecl, ret 0. Builds the table of the global source at 0x1A809080 (Global()). The original jumps into
     * Build, so eax is the global source (returned) when it returns. */
    static MapGenRandomSource *BuildGlobalTable();

    /* the global source of the generator (the object itself lives at 0x1A809080) */
    static MapGenRandomSource &Global() { return *reinterpret_cast<MapGenRandomSource *>(0x1A809080u); }

    int32_t Position() const { return position; }
    int32_t Phase() const { return phase; }

    /* data members (public so the layout asserts below can check them) */
    Entry entries[kEntryCount]; /* +0x0000 .. +0x7CFF */
    int32_t position;           /* +0x7D00 */
    int32_t phase;              /* +0x7D04 */
    int32_t fillIndex;          /* +0x7D08: the next entry index written by Build (the loop counter) */
    int32_t bestDistance;       /* +0x7D0C: the smallest distance found by the current search of Build */
    int32_t pickB;              /* +0x7D10: the b of the pair picked by Build */
    int32_t pickC;              /* +0x7D14: the c of the pair picked by Build */
    int32_t genB;               /* +0x7D18: b of the pair generation, then the index of the distance search */
    int32_t genC;               /* +0x7D1C: c of the pair generation, then the index of the best distance */
};

static_assert(offsetof(MapGenRandomSource, position) == 0x7D00, "MapGenRandomSource::position");
static_assert(offsetof(MapGenRandomSource, phase) == 0x7D04, "MapGenRandomSource::phase");
static_assert(offsetof(MapGenRandomSource, fillIndex) == 0x7D08, "MapGenRandomSource::fillIndex");
static_assert(offsetof(MapGenRandomSource, bestDistance) == 0x7D0C, "MapGenRandomSource::bestDistance");
static_assert(offsetof(MapGenRandomSource, pickB) == 0x7D10, "MapGenRandomSource::pickB");
static_assert(offsetof(MapGenRandomSource, pickC) == 0x7D14, "MapGenRandomSource::pickC");
static_assert(offsetof(MapGenRandomSource, genB) == 0x7D18, "MapGenRandomSource::genB");
static_assert(offsetof(MapGenRandomSource, genC) == 0x7D1C, "MapGenRandomSource::genC");
static_assert(sizeof(MapGenRandomSource) == 0x7D20, "MapGenRandomSource size");
static_assert(sizeof(MapGenRandomSource::Entry) == 4, "MapGenRandomSource::Entry size");

} /* namespace mapgenerator */
} /* namespace engine */

namespace engine {
namespace mapgenerator {
void CC_THISCALL MapGenHook_MapGenRandomSource_Reset(MapGenRandomSource *self);
int32_t CC_THISCALL MapGenHook_MapGenRandomSource_NextValue(MapGenRandomSource *self);
MapGenRandomSource *CC_THISCALL MapGenHook_MapGenRandomSource_Build(MapGenRandomSource *self);
MapGenRandomSource *CC_CDECL MapGenHook_MapGenRandomSource_BuildGlobalTable();
} /* namespace mapgenerator */
} /* namespace engine */

#endif

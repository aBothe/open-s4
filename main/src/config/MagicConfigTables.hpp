/* config/MagicConfigTables.hpp - MagicConfigTables: the by-race pointer tables of the "MAGIC" configuration (0x5D78B0 to
 * 0x5D79C8 in the exe's data). The exe's own tables point at the exe's globals, which the rebuild does not fill, so the
 * tables are built here. Each table has one entry per race, and the tables of a group lie one after the other, as in the
 * original: an index past 4 reads the next table. The class name is a guess from the section. */
#ifndef S4R_MAGICCONFIGTABLES_HPP
#define S4R_MAGICCONFIGTABLES_HPP

#include <stdint.h>
#include "config/TStaticConfigIntArray.hpp"

namespace config {

class MagicConfigTables {
public:
    static constexpr uint32_t kRaceCount = 5;

    /* the int array tables, in the original's order (0x5D78B0, 0x14 bytes each) */
    enum ArrayTable : uint32_t {
        SpellEffects, SpellSoundEffects, SpellCosts, SpellRadii, SpellLimitsMinimum, SpellLimitsMaximum, SpellDurations,
        PresentGoods, PresentChances, PresentAmounts, ArrayTableCount
    };

    /* the single values that follow (0x5D7978) */
    enum ValueTable : uint32_t { ConvertGoodSources, ConvertGoodTargets, TerrainSources, TerrainTargets, ValueTableCount };

    static TStaticConfigIntArray<8> *const *ByRace(ArrayTable table);
    /* the table as the readers see it: a row of dwords per race; dword 2 + i is value i */
    static const int32_t *const *Rows(ArrayTable table) { return reinterpret_cast<const int32_t *const *>(ByRace(table)); }
    static int32_t Value(ValueTable table, uint32_t race);
};

} /* namespace config */

#endif

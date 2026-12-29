/* config/MagicConfigTables.cpp - the by-race tables of the "MAGIC" configuration; see MagicConfigTables.hpp. */
#include "config/MagicConfigTables.hpp"
#include "config/ConfigVariables.hpp"
#include "config/PresentConfigs.hpp"
#include "config/SpellConfigs.hpp"

namespace config {

namespace {

typedef TStaticConfigIntArray<8> &(*ArrayAccessor)();

constexpr uint32_t kArrayCount = MagicConfigTables::ArrayTableCount * MagicConfigTables::kRaceCount;

constexpr ArrayAccessor kArrays[kArrayCount] = {
    &SpellConfigs::SpellEffectsRoman, &SpellConfigs::SpellEffectsViking, &SpellConfigs::SpellEffectsMaya, &SpellConfigs::SpellEffectsDark, &SpellConfigs::SpellEffectsTrojan,
    &SpellConfigs::SpellSoundEffectsRoman, &SpellConfigs::SpellSoundEffectsViking, &SpellConfigs::SpellSoundEffectsMaya, &SpellConfigs::SpellSoundEffectsDark, &SpellConfigs::SpellSoundEffectsTrojan,
    &SpellConfigs::SpellCostsRoman, &SpellConfigs::SpellCostsViking, &SpellConfigs::SpellCostsMaya, &SpellConfigs::SpellCostsDark, &SpellConfigs::SpellCostsTrojan,
    &SpellConfigs::SpellRadiiRoman, &SpellConfigs::SpellRadiiViking, &SpellConfigs::SpellRadiiMaya, &SpellConfigs::SpellRadiiDark, &SpellConfigs::SpellRadiiTrojan,
    &SpellConfigs::SpellLimitsMinRoman, &SpellConfigs::SpellLimitsMinViking, &SpellConfigs::SpellLimitsMinMaya, &SpellConfigs::SpellLimitsMinDark, &SpellConfigs::SpellLimitsMinTrojan,
    &SpellConfigs::SpellLimitsMaxRoman, &SpellConfigs::SpellLimitsMaxViking, &SpellConfigs::SpellLimitsMaxMaya, &SpellConfigs::SpellLimitsMaxDark, &SpellConfigs::SpellLimitsMaxTrojan,
    &SpellConfigs::SpellDurationsRoman, &SpellConfigs::SpellDurationsViking, &SpellConfigs::SpellDurationsMaya, &SpellConfigs::SpellDurationsDark, &SpellConfigs::SpellDurationsTrojan,
    &PresentConfigs::PresentGoodsRoman, &PresentConfigs::PresentGoodsViking, &PresentConfigs::PresentGoodsMaya, &PresentConfigs::PresentGoodsDark, &PresentConfigs::PresentGoodsTrojan,
    &PresentConfigs::PresentChancesRoman, &PresentConfigs::PresentChancesViking, &PresentConfigs::PresentChancesMaya, &PresentConfigs::PresentChancesDark, &PresentConfigs::PresentChancesTrojan,
    &PresentConfigs::PresentAmountsRoman, &PresentConfigs::PresentAmountsViking, &PresentConfigs::PresentAmountsMaya, &PresentConfigs::PresentAmountsDark, &PresentConfigs::PresentAmountsTrojan,
};

constexpr ConfigVariable kValues[MagicConfigTables::ValueTableCount * MagicConfigTables::kRaceCount] = {
    ConfigVariable::MAGIC_ConvertGoodRomanSrc, ConfigVariable::MAGIC_ConvertGoodVikingSrc, ConfigVariable::MAGIC_ConvertGoodMayaSrc, ConfigVariable::MAGIC_ConvertGoodDarkSrc, ConfigVariable::MAGIC_ConvertGoodTrojanSrc,
    ConfigVariable::MAGIC_ConvertGoodRomanDst, ConfigVariable::MAGIC_ConvertGoodVikingDst, ConfigVariable::MAGIC_ConvertGoodMayaDst, ConfigVariable::MAGIC_ConvertGoodDarkDst, ConfigVariable::MAGIC_ConvertGoodTrojanDst,
    ConfigVariable::MAGIC_TerrainRomanSrc, ConfigVariable::MAGIC_TerrainVikingSrc, ConfigVariable::MAGIC_TerrainMayaSrc, ConfigVariable::MAGIC_TerrainDarkSrc, ConfigVariable::MAGIC_TerrainTrojanSrc,
    ConfigVariable::MAGIC_TerrainRomanDst, ConfigVariable::MAGIC_TerrainVikingDst, ConfigVariable::MAGIC_TerrainMayaDst, ConfigVariable::MAGIC_TerrainDarkDst, ConfigVariable::MAGIC_TerrainTrojanDst,
};

}

TStaticConfigIntArray<8> *const *MagicConfigTables::ByRace(ArrayTable table)
{
    static TStaticConfigIntArray<8> *arrays[kArrayCount];
    for (uint32_t i = 0; i < kArrayCount; i++)
        arrays[i] = &kArrays[i]();
    return arrays + table * kRaceCount;
}

int32_t MagicConfigTables::Value(ValueTable table, uint32_t race)
{
    return ConfigVariables::Value(kValues[table * kRaceCount + race]);
}

} /* namespace config */

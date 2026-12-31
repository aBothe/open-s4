/* EditingBuildingKeys.cpp - 0x42A540 (cdecl, one argument, ret). The table holds the string for each index
 * (82 entries from the jump table at 0x42A6E4; each target is a "mov eax, imm; ret"). */
#include "editing/EditingBuildingKeys.hpp"

namespace editor {
namespace editing {

namespace {

constexpr uint32_t kFirstIndex = 1;
constexpr uint32_t kKeyCount = 82;

/* the strings of S4Editor.exe in index order (index 1 first) */
constexpr const char *kKeys[kKeyCount] = {
    "Buildings.WOODCUTTERHUT",
    "Buildings.FORESTERHUT",
    "Buildings.SAWMILL",
    "Buildings.STONECUTTERHUT",
    "Buildings.WATERWORKHUT",
    "Buildings.FISHERHUT",
    "Buildings.HUNTERHUT",
    "Buildings.SLAUGHTERHOUSE",
    "Buildings.MILL",
    "Buildings.BAKERY",
    "Buildings.GRAINFARM",
    "Buildings.ANIMALRANCH",
    "Buildings.DONKEYRANCH",
    "Buildings.STONEMINE",
    "Buildings.IRONMINE",
    "Buildings.GOLDMINE",
    "Buildings.COALMINE",
    "Buildings.SULFURMINE",
    "Buildings.SMELTGOLD",
    "Buildings.SMELTIRON",
    "Buildings.TOOLSMITH",
    "Buildings.WEAPONSMITH",
    "Buildings.VEHICLEHALL",
    "Buildings.BARRACKS",
    "Buildings.CHARCOALMAKER",
    "Buildings.TRAININGCENTER",
    "Buildings.HEALERHUT",
    "Buildings.AMMOMAKERHUT",
    "Buildings.GUNPOWDERMAKERHUT",
    "Buildings.LANDSCAPEMAKERHUT",
    "Buildings.SHIPYARD",
    "Buildings.PORT",
    "Buildings.MARKETPLACE",
    "Buildings.STORAGEAREA",
    "Buildings.VINYARD",
    "Buildings.AGAVEFARMERHUT",
    "Buildings.TEQUILAMAKERHUT",
    "Buildings.BEEKEEPERHUT",
    "Buildings.MEADMAKERHUT",
    "Buildings.RESIDENCESMALL",
    "Buildings.RESIDENCEMEDIUM",
    "Buildings.RESIDENCEBIG",
    "Buildings.SMALLTEMPLE",
    "Buildings.BIGTEMPLE",
    "Buildings.LOOKOUTTOWER",
    "Buildings.GUARDTOWERSMALL",
    "Buildings.GUARDTOWERBIG",
    "Buildings.CASTLE",
    "Buildings.MUSHROOMFARM",
    "Buildings.DARKTEMPLE",
    "Buildings.FORTRESS",
    "Buildings.PORT",
    "Buildings.PORT",
    "Buildings.PORT",
    "Buildings.PORT",
    "Buildings.PORT",
    "Buildings.PORT",
    "Buildings.SHIPYARD",
    "Buildings.SHIPYARD",
    "Buildings.SHIPYARD",
    "Buildings.SHIPYARD",
    "Buildings.SHIPYARD",
    "Buildings.SHIPYARD",
    "Buildings.EYECATCHER01",
    "Buildings.EYECATCHER02",
    "Buildings.EYECATCHER03",
    "Buildings.EYECATCHER04",
    "Buildings.EYECATCHER05",
    "Buildings.EYECATCHER06",
    "Buildings.EYECATCHER07",
    "Buildings.EYECATCHER08",
    "Buildings.EYECATCHER09",
    "Buildings.EYECATCHER10",
    "Buildings.EYECATCHER11",
    "Buildings.EYECATCHER12",
    "Buildings.SHIPYARD",
    "Buildings.SHIPYARD",
    "Buildings.PORT",
    "Buildings.PORT",
    "Buildings.MANACOPTERHALL",
    "Buildings.SUNFLOWEROILMAKERHUT",
    "Buildings.SUNFLOWERFARMERHUT",
};

} // namespace

const char *BuildingKeys::Key(uint32_t index) {
    uint32_t position = index - kFirstIndex;
    if (position >= kKeyCount)
        return nullptr; /* the original leaves 0 in eax */
    return kKeys[position];
}

const char *CC_CDECL S4R_BuildingKeys_Key(uint32_t index) { return BuildingKeys::Key(index); }

} // namespace editing
} // namespace editor

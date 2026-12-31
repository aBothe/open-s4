/* CellVariants.cpp - 0x41FB50 (see CellVariants.hpp). The random draws happen in the order of the original: for the types
 * 32 and 34 first the value below 15, then the value below 11. The jump tables of the original (0x41FCA0 / 0x41FCAC, and
 * 0x41FD10 / 0x41FD20) are read from the exe: types 0..7, 96..99 use one case, 32 and 34 another, the rest is zero. */
#include "world/CellVariants.hpp"

#include "editing/EditingRandomSequence.hpp"
#include "objects/ObjectRecordList.hpp"
#include "views/MapMarks.hpp"
#include "world/WorldBrushSupport.hpp"

namespace editor {
namespace world {

void CC_CDECL CellVariants::Assign(int32_t randomized) {
    objects::ObjectRecordList *buildings = BuildingList();
    if (buildings != nullptr)
        objects::S4R_ObjectRecordList_ClearCounter180C(buildings);

    int32_t width = MapWidth();
    int32_t cellCount = width * width;

    if (randomized == 0) {
        for (int32_t cell = 0; cell < cellCount; ++cell) {
            CellInformation()[cell].unknown3 = 0;
            views::S4R_UpdateCellMark(cell);
        }
        return;
    }

    for (int32_t cell = 0; cell < cellCount; ++cell) {
        uint8_t type = Ground()[cell].type;
        if (type <= 7 || (type >= 96 && type <= 99)) {
            /* case 0x41FBDA: 1 to 15 */
            CellInformation()[cell].unknown3 = static_cast<uint8_t>(editing::S4R_RandomSequence_NextBelow(15) + 1);
        } else if (type == 32 || type == 34) {
            /* case 0x41FBFB: a random value 1 to 15, plus a group value from the second draw */
            uint8_t variant = static_cast<uint8_t>(editing::S4R_RandomSequence_NextBelow(15) + 1);
            uint32_t draw = editing::S4R_RandomSequence_NextBelow(11);
            uint8_t group;
            if (draw > 9)
                group = 0x50;
            else if (draw <= 3)
                group = 0x10;
            else if (draw <= 7)
                group = 0x20;
            else if (draw == 8)
                group = 0x30;
            else
                group = 0x40;
            CellInformation()[cell].unknown3 = static_cast<uint8_t>(group + variant);
        } else {
            /* case 0x41FC74 */
            CellInformation()[cell].unknown3 = 0;
        }
        views::S4R_UpdateCellMark(cell);
    }
}

} // namespace world
} // namespace editor

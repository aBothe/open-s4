/* PlacementToolLists.hpp - the lists that the placement keys change at a point: the map object cells (0x48DAF4), the tool
 * entry list 6 (0x48DAF8) and the tool entry list 8 (0x48DAFC). The removal of an object and its entries is the same steps
 * wherever the listing takes them (0x41A9FE to 0x41AA2C): RemoveObjectAt, then RemoveEntry with mode 0xFF on list 6, then
 * Remove with force 0 on list 8. */
#pragma once

#include <stdint.h>

#include "Original.hpp"
#include "tools/MapObjectCells.hpp"
#include "tools/ToolEntryList6.hpp"
#include "tools/ToolEntryList8.hpp"

namespace editor {
namespace placement {

/* 0x48DAF4: the map object cells */
inline tools::MapObjectCells *ObjectCells() { return OriginalGlobal<tools::MapObjectCells *>(0x48DAF4); }

/* 0x48DAF8: the tool entry list 6 */
inline tools::ToolEntryList6 *ToolList6() { return OriginalGlobal<tools::ToolEntryList6 *>(0x48DAF8); }

/* 0x48DAFC: the tool entry list 8 */
inline tools::ToolEntryList8 *ToolList8() { return OriginalGlobal<tools::ToolEntryList8 *>(0x48DAFC); }

/* 0x46C8D4: the chosen player (a guess from its use: the party or player of the random map setup) */
inline int32_t &ChosenPlayer() { return OriginalGlobal<int32_t>(0x46C8D4); }

/* the list 6 entry (mode 0xFF) and the list 8 entry (force 0) of a point (0x41AA0B to 0x41AA27) */
inline void RemoveToolEntriesAt(int32_t pointX, int32_t pointY) {
    ToolList6()->RemoveEntry(pointX, pointY, 0xFF);
    ToolList8()->Remove(pointX, pointY, 0);
}

/* the object cell and the entries of a point (0x41A9FE to 0x41AA27): the removal with the shift flag */
inline void RemoveObjectAndToolEntriesAt(int32_t pointX, int32_t pointY) {
    ObjectCells()->RemoveObjectAt(pointX, pointY);
    RemoveToolEntriesAt(pointX, pointY);
}

} // namespace placement
} // namespace editor

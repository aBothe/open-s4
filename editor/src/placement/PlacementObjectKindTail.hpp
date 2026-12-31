/* PlacementObjectKindTail.hpp - the object step that the random-kind keys and the weighted keys of 0x4182F0 share: the
 * placement of one object of a kind at the point, or its removal. The listing's blocks 0x418CF5 to 0x418D35 (control clear,
 * AddObject with testOnly 0 at 0x413460) and 0x418D19 to 0x418D35 (control set, RemoveObjectAt at 0x4140C0), with the shift
 * flag going to 0x41A9FE (RemoveObjectAt and the tool entries of the point). With the control or the shift flag the object
 * is removed (and with shift its entries too), otherwise AddObject with testOnly 0. */
#pragma once

#include <stdint.h>

#include "placement/PlacementFrame.hpp"
#include "placement/PlacementToolLists.hpp"

namespace editor {
namespace placement {

inline void RemoveOrAddObjectOfKind(const PlacementFrame &frame, int32_t kind, int32_t pointX, int32_t pointY) {
    if (frame.controlFlag != 0 || frame.shiftFlag != 0) {
        ObjectCells()->RemoveObjectAt(pointX, pointY);
        if (frame.shiftFlag != 0) {
            RemoveToolEntriesAt(pointX, pointY);
        }
        return;
    }
    ObjectCells()->AddObject(pointX, pointY, kind, 0);
}

} // namespace placement
} // namespace editor

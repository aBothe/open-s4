/* StampCell.hpp - one of the pending cells of ObjectRecordList (6 bytes, up to 1024 of them from +0xC), stamped into the
 * map by ObjectRecordList::StampPendingCells (0x416660). The offsets are relative to the list's origin. Names are guesses. */
#ifndef EDITOR_OBJECTS_STAMPCELL_HPP
#define EDITOR_OBJECTS_STAMPCELL_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor {
namespace objects {

struct StampCell {
    int8_t offsetX;      /* +0 */
    int8_t offsetY;      /* +1 */
    uint8_t unknown2[2]; /* +2 */
    uint8_t kind;        /* +4 */
    uint8_t unknown5;    /* +5 */
};

static_assert(sizeof(StampCell) == 6, "StampCell is 6 bytes");
static_assert(offsetof(StampCell, kind) == 4, "StampCell::kind");

} // namespace objects
} // namespace editor

#endif

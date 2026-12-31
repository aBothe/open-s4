/* CursorCheck.hpp - 0x417DF0 with its second part 0x417F00, and 0x4106A0: what the cursor shows over a map cell for the chosen tool
 * command (whether the thing can be put there). The name of the class is a guess. */
#ifndef EDITOR_OBJECTS_CURSORCHECK_HPP
#define EDITOR_OBJECTS_CURSORCHECK_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace objects {

class CursorCheck {
public:
    /* 0x417DF0 (cdecl: cell column, cell row, command; ret; returns 1 or 0 in eax). Command 1 is the building tool; the
     * other commands test objects (from 501), entries (from 400 and from 1000) and ground (from 300). */
    static int32_t CC_CDECL Show(int32_t x, int32_t y, int32_t command);

    /* 0x4106A0 (cdecl: the window; ret): replaces the settings object with the cursor picture (0x46CE54) by a new one
     * for the chosen brush and record, shows nothing on it yet and redraws the window. The name is a guess. */
    static void CC_CDECL RecreatePicture(void *window);

private:
    static int32_t ShowBuilding(int32_t x, int32_t y);
    static void SetCursorState(bool allowed);
};

} // namespace objects
} // namespace editor

#endif

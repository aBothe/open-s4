/* EditingBuildingKeys.hpp - the key of a building kind (guess: the names "Buildings.WOODCUTTERHUT" ... that the editor's
 * text lookups use). The 82 string constants are in S4Editor.exe's data (copied addresses, as in the listing). The index is
 * 1 to 82 and any other value gives null. Some indices share a string (the original's table does too). */
#ifndef S4E_EDITING_EDITINGBUILDINGKEYS_HPP
#define S4E_EDITING_EDITINGBUILDINGKEYS_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

class BuildingKeys {
public:
    /* 0x42A540 (cdecl, one argument: the index; ret; returns eax = the string, or 0 for an index outside 1 to 82) */
    static const char *Key(uint32_t index);
};

const char *CC_CDECL S4R_BuildingKeys_Key(uint32_t index); /* 0x42A540 hook entry */

} // namespace editing
} // namespace editor

#endif

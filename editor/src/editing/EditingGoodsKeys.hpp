/* EditingGoodsKeys.hpp - the key of a goods kind (guess: the names "Goods.AGAVE" ... "Goods.PIG" that the editor's text
 * lookups use). The 42 string constants are in S4Editor.exe's data (copied addresses, as the table in the listing); the
 * index is 1 to 42 and any other value gives null. No class of the rebuild owns the table yet: static members of this
 * class hold it. */
#ifndef S4E_EDITING_EDITINGGOODSKEYS_HPP
#define S4E_EDITING_EDITINGGOODSKEYS_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

class GoodsKeys {
public:
    /* 0x42A380 (cdecl, one argument: the index; ret; returns eax = the string, or 0 for an index outside 1 to 42) */
    static const char *Key(uint32_t index);
};

const char *CC_CDECL S4R_GoodsKeys_Key(uint32_t index); /* 0x42A380 hook entry */

} // namespace editing
} // namespace editor

#endif

/* VictoryConditionScript.hpp - writes the Lua script of the victory conditions into the script buffer 0x49474C
 * (0x42A830) and tells whether a category has anything to check (0x42D560). Free functions. */
#ifndef S4E_EDITING_VICTORYCONDITIONSCRIPT_HPP
#define S4E_EDITING_VICTORYCONDITIONSCRIPT_HPP

#include <stdint.h>

#include "msvc6.h"
#include "editing/VictoryConditionRecord.hpp"

namespace editor {
namespace editing {

/* 0x42A830 (cdecl, one argument; ret; no result). A script in the buffer that does not start with the generator's first
 * line is left alone. */
void CC_CDECL S4R_WriteVictoryConditionScript(const VictoryConditionRecord *record);

/* 0x42D560 (cdecl, the record by value, then the category: 1 parties, 2 buildings, 3 areas, 4 time, 5 goods; ret;
 * returns 1 when the category is switched on and has an entry, else 0) */
int32_t CC_CDECL S4R_HasVictoryCondition(VictoryConditionRecord record, int32_t category);

} // namespace editing
} // namespace editor

#endif

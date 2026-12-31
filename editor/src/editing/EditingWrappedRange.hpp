/* EditingWrappedRange.hpp - 0x428640: a test on five 32-bit values (cdecl, five stack arguments, ret; the result is 0 or 1 in
 * eax). Its meaning is not known (guess: whether a range of length `size` that starts at `origin` and wraps at `secondOrigin`
 * contains `position` at `offset`). */
#ifndef S4E_EDITING_EDITINGWRAPPEDRANGE_HPP
#define S4E_EDITING_EDITINGWRAPPEDRANGE_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

/* 0x428640 (cdecl, five stack arguments, ret; returns 1 or 0 as int32, eax is set in full) */
int32_t CC_CDECL S4R_WrappedRangeContains(int32_t origin, int32_t secondOrigin, int32_t size, int32_t position, int32_t offset);

} // namespace editing
} // namespace editor

#endif

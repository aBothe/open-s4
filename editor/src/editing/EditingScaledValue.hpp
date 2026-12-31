/* EditingScaledValue.hpp - 0x42A360 (cdecl, no arguments, ret). It multiplies two float constants of S4Editor.exe (0x44857C and
 * 0x4455A0) in x87 precision, converts the product to an integer with the CRT helper at 0x44455C (truncates) and stores the
 * integer in the global 0x4A474C. eax is left as the integer. Meaning unknown (guess: a scale of the map view). */
#ifndef S4E_EDITING_EDITINGSCALEDVALUE_HPP
#define S4E_EDITING_EDITINGSCALEDVALUE_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

/* 0x42A360 (cdecl, no arguments, ret; returns the stored integer in eax) */
int32_t CC_CDECL S4R_ScaledValueToGlobal4A474C();

} // namespace editing
} // namespace editor

#endif

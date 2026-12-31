/* EditingRecordCopy.hpp - two copies of a 0x53 byte editor record (guess: a record of the editor's object lists; its
 * meaning is not known). The copy runs forward in 20 dwords, one word and one byte, as the original's rep movsd / movsw /
 * movsb do. Ten 16-bit words at offset 0x0A are then mapped: each low byte 0x08 becomes 0xFF (0x42D120), or 0xFF becomes
 * 0x08 (0x42D150). No class of the rebuild owns these copies, so they are free functions. */
#ifndef S4E_EDITING_EDITINGRECORDCOPY_HPP
#define S4E_EDITING_EDITINGRECORDCOPY_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

/* 0x42D120 (cdecl, two arguments: the source, then the destination; ret; returns eax = destination + 0x1E) */
uint8_t *CC_CDECL S4R_CopyRecordMapEightToFf(const uint8_t *source, uint8_t *destination);

/* 0x42D150 (cdecl, two arguments: the destination, then the source; ret; returns eax = destination + 0x1E) */
uint8_t *CC_CDECL S4R_CopyRecordMapFfToEight(uint8_t *destination, const uint8_t *source);

} // namespace editing
} // namespace editor

#endif

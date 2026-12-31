/* EditingRecordDefaults.hpp - 0x42B3C0: writes the default 0x53 byte record (the layout of EditingRecordCopy.hpp) into the
 * caller's buffer and clears five flag bytes. The record is built on the stack byte by byte in the original and copied
 * with rep movsd / movsw / movsb; its words at 0x0A to 0x1D are 0x01FF (low byte 0xFF, high byte 1), and the bytes at
 * 0x4C, 0x4F and 0x52 are 1 (guess: the defaults of the editor's entries). No class of the rebuild owns it: free function. */
#ifndef S4E_EDITING_EDITINGRECORDDEFAULTS_HPP
#define S4E_EDITING_EDITINGRECORDDEFAULTS_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

/* 0x42B3C0 (cdecl, six arguments: the record, then five byte pointers that are set to 0; ret; returns eax = 0) */
uint32_t CC_CDECL S4R_InitRecordDefaults(uint8_t *record, uint8_t *clearedByte2, uint8_t *clearedByte3,
                                         uint8_t *clearedByte4, uint8_t *clearedByte5, uint8_t *clearedByte6);

} // namespace editing
} // namespace editor

#endif

/* EditingFileChecksum.hpp - reads a whole file into a buffer and returns the checksum of everything after its first 8
 * bytes (the 8 bytes are a header, guess). No class of the rebuild owns the read, so it is a free function. */
#ifndef S4E_EDITING_EDITINGFILECHECKSUM_HPP
#define S4E_EDITING_EDITINGFILECHECKSUM_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

/* 0x428C30 (cdecl, two arguments: the file handle, then a pointer to a failure flag; ret; returns eax).
 * The flag is set to 0 first and to 1 when the buffer cannot be allocated (the result is then 0). ReadFile's result
 * is not checked, as in the original. The checksum is 0x411010 (the same code as the game's 0x4E99D0) of the bytes after
 * the first 8, with a count that wraps below zero for files shorter than 8 bytes. */
uint32_t CC_CDECL S4R_ReadFileBodyChecksum(void *file, uint32_t *failureFlag);

} // namespace editing
} // namespace editor

#endif

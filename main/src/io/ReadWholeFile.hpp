/* io/ReadWholeFile.hpp - the whole-file reader of the game's XML and data loaders (0x58A8C0, see ReadWholeFile.cpp) */
#ifndef S4R_IO_READWHOLEFILE_HPP
#define S4R_IO_READWHOLEFILE_HPP

#include "msvc6.h"

/* 0x58A8C0 (cdecl, two arguments: the file name, the out size; ret 0; returns the buffer): the file's whole content in a new
   block of size + 1 bytes, its last byte 0. The block is not freed here: the caller frees it. */
uint8_t *CC_CDECL S4R_ReadWholeFile(const char *fileName, uint32_t *outSize);

#endif

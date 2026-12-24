/* io/OpenFileList.hpp - BaseLib's list of open files: a static array of OpenFileEntry at 0x00A32ED8, its count at
 * 0x00666FEC. The list is filled by the original tracked fopen (0x59ED00 -> 0x59F000, still original). */
#ifndef S4R_OPENFILELIST_HPP
#define S4R_OPENFILELIST_HPP

#include <stdint.h>
#include "io/FileCommon.hpp"
#include "io/OpenFileEntry.hpp"
#include "s4.h"

namespace io {

struct OpenFileList {
    /* the number of entries in use (a global int at 0x00666FEC) */
    static int32_t &Count() { return GAME_VAR(int32_t, 0x00666FEC); }

    /* the array itself (not a pointer to it): entry i is at Table()[i] */
    static OpenFileEntry *Table() { return reinterpret_cast<OpenFileEntry *>(0x00A32ED8); }

    /* 0x59F1D0 (cdecl, one argument; ret 0): the entry whose FILE* is the argument, or null */
    static OpenFileEntry *FindByFile(MsvcFile *file);
};

/* 0x59F210 (cdecl, four arguments; ret 0): the entry of a FILE* given to a close or read call. The caller passes the
 * name of the function (fn) and the source file and line. A null FILE* or an unknown one is reported through BaseLib's
 * error reporter (0x59EDB0) and gives null. */
OpenFileEntry *FindOpenFile(MsvcFile *file, const char *fn, const char *srcFile, int32_t line);

/* 0x59F0F0 (cdecl, one argument; ret 0): removes an entry. The original releases its three strings (0x59F120), then
 * moves the last entry into its place. */
void RemoveOpenFile(OpenFileEntry *entry);

} // namespace io

/* the hooks for the original addresses (declared for main\src\dllmain.cpp) */
CC_CDECL io::OpenFileEntry *S4R_io_FindOpenFile(io::MsvcFile *file, const char *fn, const char *srcFile, int32_t line); /* 0x59F210 */
CC_CDECL void S4R_io_RemoveOpenFile(io::OpenFileEntry *entry);                                                        /* 0x59F0F0 */
CC_CDECL io::OpenFileEntry *S4R_io_OpenFileList_FindByFile(io::MsvcFile *file);                                       /* 0x59F1D0 */

#endif

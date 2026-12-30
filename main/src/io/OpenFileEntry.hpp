/* io/OpenFileEntry.hpp - one entry of BaseLib's list of open files (the debug bookkeeping of its tracked fopen).
 * The list is a static array of 36-byte entries at 0x00A32ED8; its count is at 0x00666FEC (see io/OpenFileList.hpp). */
#ifndef S4R_OPENFILEENTRY_HPP
#define S4R_OPENFILEENTRY_HPP

#include <stddef.h>
#include <stdint.h>
#include "io/FileCommon.hpp"
#include "io/MsvcFile.hpp"

namespace io {

struct OpenFileEntry {                   /* 0x24 bytes: nine dwords, copied as a block by RemoveOpenFile */
    MsvcFile *file;                      /* +0x00: the FILE* the entry tracks (searched by FindOpenFile) */
    const char *name;                    /* +0x04: the file name (released by the original 0x59F120) */
    char *modeText;                      /* +0x08: copy of the mode argument of the open; released by the original 0x59F120 */
    int32_t sourceLine;                  /* +0x0C: the line of the opening call (the fopen message prints it with %d) */
    char *sourceFile;                    /* +0x10: copy of the source file of the opening call; released by the original 0x59F120 */
    int32_t modeIndex;                   /* +0x14: index of the mode text in the table at 0x00666FD8 */
    uint32_t openFlags;                  /* +0x18: the flags the mode parser gave the open (not read by the rebuilt code) */
    uint32_t field1C;                    /* +0x1C: not read by the rebuilt code */
    uint32_t field20;                    /* +0x20: not read by the rebuilt code */

    /* 0x59F120 (cdecl, the entry as its one argument; ret 0): frees the name and the two strings of the entry, unless its FILE*
       is one of the three standard streams (those entries keep their strings). Called by RemoveOpenFile. */
    void ReleaseStrings();
};

static_assert(sizeof(OpenFileEntry) == 0x24, "OpenFileEntry is nine dwords");
static_assert(offsetof(OpenFileEntry, file) == 0x00, "file");
static_assert(offsetof(OpenFileEntry, name) == 0x04, "name");
static_assert(offsetof(OpenFileEntry, modeText) == 0x08, "modeText");
static_assert(offsetof(OpenFileEntry, sourceLine) == 0x0C, "sourceLine");
static_assert(offsetof(OpenFileEntry, sourceFile) == 0x10, "sourceFile");
static_assert(offsetof(OpenFileEntry, modeIndex) == 0x14, "modeIndex");

} // namespace io

#endif

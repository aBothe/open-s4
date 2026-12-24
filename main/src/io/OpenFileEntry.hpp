/* io/OpenFileEntry.hpp - one entry of BaseLib's list of open files (the debug bookkeeping of its tracked fopen).
 * The list is a static array of 36-byte entries at 0x00A32ED8; its count is at 0x00666FEC (see io/OpenFileList.hpp). */
#ifndef S4R_OPENFILEENTRY_HPP
#define S4R_OPENFILEENTRY_HPP

#include <stddef.h>
#include <stdint.h>
#include "io/FileCommon.hpp"

namespace io {

struct OpenFileEntry {                   /* 0x24 bytes: nine dwords, copied as a block by RemoveOpenFile */
    MsvcFile *file;                      /* +0x00: the FILE* the entry tracks (searched by FindOpenFile) */
    const char *name;                    /* +0x04: the file name (released by the original 0x59F120) */
    char *field08;                       /* +0x08: released by the original 0x59F120 */
    int32_t field0C;                     /* +0x0C: a line number of the opening call (unnamed; the fopen message prints it with %d) */
    char *field10;                       /* +0x10: released by the original 0x59F120 */
    int32_t modeIndex;                   /* +0x14: index of the mode text in the table at 0x00666FD8 */
    uint32_t field18;                    /* +0x18: not read by the rebuilt code */
    uint32_t field1C;                    /* +0x1C: not read by the rebuilt code */
    uint32_t field20;                    /* +0x20: not read by the rebuilt code */

    /* 0x59F120 (cdecl, the entry as its one argument; ret 0): frees the name and the two strings of the entry, unless its FILE*
       is one of the three standard streams (those entries keep their strings). Called by RemoveOpenFile. */
    void ReleaseStrings();
};

static_assert(sizeof(OpenFileEntry) == 0x24, "OpenFileEntry is nine dwords");
static_assert(offsetof(OpenFileEntry, file) == 0x00, "file");
static_assert(offsetof(OpenFileEntry, name) == 0x04, "name");
static_assert(offsetof(OpenFileEntry, field08) == 0x08, "field08");
static_assert(offsetof(OpenFileEntry, field0C) == 0x0C, "field0C");
static_assert(offsetof(OpenFileEntry, field10) == 0x10, "field10");
static_assert(offsetof(OpenFileEntry, modeIndex) == 0x14, "modeIndex");

} // namespace io

#endif

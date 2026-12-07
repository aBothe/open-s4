/* io/CLibraryArchive.hpp - the library archive object at 0xA32D10 (game.lib, gfx.lib): the directory and file lists
 * of the packed library files. The class name is a guess (the object has no RTTI of its own); the layout is checked
 * by the static_asserts in CLibraryArchive.cpp. Only the members rebuilt so far are declared; the rest of the object
 * is not named. */
#ifndef S4R_CLIBRARYARCHIVE_HPP
#define S4R_CLIBRARYARCHIVE_HPP

#include "msvc6.h"

namespace io {
namespace archive {

/* one entry of a library's file table (the 0x18-byte record of the table at the end of the library) */
struct SArchiveRecord {
    uint32_t offset;       /* +0x00: data offset in the library */
    uint32_t stored;       /* +0x04: stored size */
    uint32_t unpacked;     /* +0x08: unpacked size */
    uint16_t dirIndex;     /* +0x0C: directory index */
    uint16_t pad0;         /* +0x0E */
    uint16_t flags;        /* +0x10: bit 0 = packed */
    uint16_t pad1;         /* +0x12 */
    uint32_t extra;        /* +0x14 */
};

struct SArchiveFile;

/* a directory of the archive (0x10 bytes) */
struct SArchiveDir {
    char *name;            /* +0x00 */
    uint16_t flags;        /* +0x04: bit 0 = sorted */
    uint16_t count;        /* +0x06 */
    uint16_t cap;          /* +0x08 */
    uint16_t pad;          /* +0x0A */
    SArchiveFile *files;   /* +0x0C */
};

/* a file of a directory (0x20 bytes) */
struct SArchiveFile {
    char *name;            /* +0x00 */
    uint16_t flags;        /* +0x04 */
    uint16_t pad;          /* +0x06 */
    uint32_t offset;       /* +0x08 */
    uint32_t stored;       /* +0x0C */
    uint32_t unpacked;     /* +0x10 */
    uint16_t index;        /* +0x14: 0xFFFC when the file also exists on disk (the disk copy is used) */
    uint16_t pad2;         /* +0x16 */
    uint32_t extra;        /* +0x18 */
    uint32_t reserved;     /* +0x1C */
};

class CLibraryArchive {
public:
    /* 0x59d820: the directory of that name (added when it is new) */
    SArchiveDir *AddDir(const char *name);
    /* 0x59d940: inserts a file of a library record into a directory, or overwrites an existing entry. The entry gets the low word of `id` (the library index, the fourth argument); bit 0 of `flags` (the fifth argument) keeps an existing entry. */
    void InsertFile(SArchiveDir *dir, const char *name, const SArchiveRecord *rec, uint32_t id, uint16_t flags);
    /* 0x59d470: shrinks the lists and sorts them (bit 0 of the flags) */
    void Finish();

    uint8_t head[0x1C];
    uint32_t dirCap;       /* +0x1C */
    uint32_t dirCount;     /* +0x20 */
    uint8_t middle[0x1C0 - 0x24];
    SArchiveDir *dirs;     /* +0x1C0 */
    uint32_t dirFlags;     /* +0x1C4: bit 0 = directories sorted */
};

/* hook entry points (thiscall, the object in ECX) */
SArchiveDir *CC_THISCALL S4R_CLibraryArchive_AddDir(CLibraryArchive *self, const char *name);
void CC_THISCALL S4R_CLibraryArchive_InsertFile(CLibraryArchive *self, SArchiveDir *dir, const char *name, const SArchiveRecord *rec, uint32_t id, uint16_t flags);
void CC_THISCALL S4R_CLibraryArchive_Finish(CLibraryArchive *self);

}
}

#endif
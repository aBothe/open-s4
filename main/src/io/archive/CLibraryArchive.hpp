/* io/archive/CLibraryArchive.hpp - the library archive object at 0xA32D10 (game.lib, gfx.lib): the libraries, the
 * directories and the files of the packed library files. The class name is a guess (the object has no RTTI of its own);
 * the layout is checked by the static_asserts in CLibraryArchive.cpp. The rest of the object is not named. */
#ifndef S4R_CLIBRARYARCHIVE_HPP
#define S4R_CLIBRARYARCHIVE_HPP

#include "msvc6.h"
#include "io/archive/SArchiveWriteState.hpp"

namespace io {
namespace archive {

/* one entry of a library's file table (the 0x18-byte record at the end of the library) */
struct SArchiveRecord {
    uint32_t offset;       /* +0x00: data offset in the library */
    uint32_t stored;       /* +0x04: stored size */
    uint32_t unpacked;     /* +0x08: unpacked size */
    uint16_t dirIndex;     /* +0x0C: directory index (0xFFFF: the root) */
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
    io::archive::SArchiveFile *files;   /* +0x0C */
};

/* a file of a directory (0x20 bytes) */
struct SArchiveFile {
    char *name;            /* +0x00 */
    uint16_t flags;        /* +0x04 */
    uint16_t pad;          /* +0x06 */
    uint32_t offset;       /* +0x08 */
    uint32_t stored;       /* +0x0C */
    uint32_t unpacked;     /* +0x10 */
    uint16_t index;        /* +0x14: the library; 0xFFFC when the file also exists on disk (the disk copy is used) */
    uint16_t pad2;         /* +0x16 */
    uint32_t extra;        /* +0x18 */
    uint32_t reserved;     /* +0x1C */
};

/* an open file: the key the game's file reads use (0x1C bytes) */
struct SArchiveOpen {
    uint32_t position;     /* +0x00: the read position (the bytes read so far) */
    uint16_t flags;        /* +0x04: the size of the buffer (the open's second argument) */
    uint16_t pad;          /* +0x06 */
    uint32_t link;         /* +0x08: -1 */
    void *data;            /* +0x0C */
    uint32_t key;          /* +0x10 */
    io::archive::SArchiveFile *entry;   /* +0x14 */
    io::archive::SArchiveOpen *next;    /* +0x18: the next node of the bucket */
};

/* a slot of the library cache: one per open library (the list is ordered from the oldest to the newest) */
struct SArchiveSlot {
    uint32_t index;        /* +0x00: the library, -1 when free */
    io::archive::SArchiveSlot *newer;   /* +0x04 */
    io::archive::SArchiveSlot *older;   /* +0x08 */
};

/* one library (0x18 bytes) */
struct SArchiveLib {
    char *name;            /* +0x00 */
    uint32_t handle;       /* +0x04: 0 when closed; the open handle (cache) */
    uint8_t *view;         /* +0x08: the mapped view of the library (MapKey) */
    void *mapping;         /* +0x0C: the file mapping */
    uint32_t refcount;     /* +0x10: the views in use */
    uint32_t size;         /* +0x14: file size */
};

class CLibraryArchive {
public:
    /* the game.lib / gfx.lib archive, a singleton object (0x00A32D10 in the exe, 0x1C8 bytes): the original passes the address
       as this (mov ecx, 0xA32D10), so it is an object and not a pointer variable; zero until the startup list initialises it */
    static CLibraryArchive &Instance()
    {
        alignas(8) static uint8_t storage[0x1C8];
        return *reinterpret_cast<CLibraryArchive *>(storage);
    }
    /* 0x59cf60: mounts a library (its file table: directories and files); returns 1, or 6 / 7 on failure */
    int Mount(const char *name, uint32_t unused);
    /* 0x59d820: the directory of that name (added when it is new) */
    io::archive::SArchiveDir *AddDir(const char *name);
    /* 0x59d940: inserts a file of a library record into a directory, or overwrites an existing entry */
    void InsertFile(io::archive::SArchiveDir *dir, const char *name, const io::archive::SArchiveRecord *rec, uint32_t id, uint16_t flags);
    /* 0x59d470: shrinks the lists and sorts them (bit 0 of the flags) */
    void Finish();
    /* 0x59d780: the directory of that name (NULL: the root); the sorted directories are searched by bsearch */
    io::archive::SArchiveDir *FindDir(const char *name);
    /* 0x59df30: splits a path into the directory and the file name (the last backslash); false when there is no file name */
    bool SplitName(const char *name, char *dirBuf, char *fileBuf);
    /* 0x59e510: closes an open file (removes its node from the bucket and frees it) */
    void CloseKey(uint32_t key);
    /* 0x59e580: moves the read position (whence 0 start, 1 current, 2 end); returns the new position */
    int SeekKey(uint32_t key, int32_t offset, int32_t whence);
    /* 0x59e6b0: maps the library of the file (once, with a count) and returns the file's address; NULL on failure */
    uint8_t *MapKey(uint32_t key);
    /* 0x59e7f0: releases a view from MapKey; the library is unmapped when its count drops to zero */
    void UnmapView(uint8_t *p);
    /* 0x59e8a0: whether the file exists in the archive (and not on disk) */
    bool HasFile(const char *name);
    /* 0x59e630 (thiscall, one argument: the path; ret 4): the size of the file of that path, the unpacked size when it is
       packed, else the stored size; -1 when the path is not in the archive or the file is on disk (index 0xFFFC) */
    int SizeFile(const char *name);
    /* 0x59e600: the size of the file with that key (the unpacked size of a packed file, else the stored size); -1 when none */
    int SizeKey(uint32_t key);
    /* 0x59e180: reads up to size bytes of the file with that key into dst; returns the count, -1 on error, -2 at the end */
    int ReadKey(uint32_t key, void *dst, uint32_t size);
    /* 0x59db70 (thiscall, four stack arguments, ret 0x10): the whole file of an open key into dst. A packed file is
       checked against `checksum` and decoded; bit 0 of rawRead takes the stored bytes as they are. Returns the byte
       count, or -1 on failure. */
    int ReadEntry(uint32_t key, void *dst, uint32_t checksum, uint32_t rawRead);
    /* 0x59dd60: the handle of a library (opened when needed, through the cache of slots); -1 on failure */
    int OpenLibrary(int32_t index);
    /* 0x59dec0: moves a slot to the newest end of the cache list */
    void MoveSlotToNewest(io::archive::SArchiveSlot *slot);
    /* 0x59dfe0: the open file with that key (NULL when none) */
    io::archive::SArchiveOpen *FindOpen(uint32_t key);
    /* 0x59bc40 (thiscall, one argument, ret 4): the empty state, the slot cache of slotCount slots (at least 4 when the count is below 2 for the limit), the buckets
       cleared, then ClearTables; returns this. Defined in CLibraryArchive_Lifetime.cpp. */
    CLibraryArchive *Init(int32_t slotCount);
    /* 0x59bd10: unmaps and closes the views of the libraries, releases the node lists (0x59cc20), ClearTables, then deletes the slots. */
    void CloseAll();
    /* 0x59d5f0 (also reached by the jump at 0x59db60): frees the libraries (names, handles), the directories with their files, the open nodes, and resets the slot list. */
    void ClearTables();
    /* 0x59e010: opens a file of the archive by its path; returns the key of the open file, or -1 */
    int OpenFile(const char *name, uint32_t size);

    /* the nodes of the three lists at the head of the object. Only their release (0x59CC20) is known: the strings each
     * frees and where its link is; the names say that and no more */
    /* a root of the library build (0x14 bytes, the list at +0): strings are the root path, the file mask and the prefix inside the library */
    struct ThreeStringNode { char *strings[3]; uint32_t flags; ThreeStringNode *next; };
    /* a directory of the build (0x10 bytes, the list at +4; index is its number, -1 when none), a queued directory
     * (strings[0] is its relative path) or a source descriptor (strings[0] the root path, strings[1] the "Root:" text) */
    struct TwoStringNode { char *strings[2]; uint32_t index; TwoStringNode *next; };
    /* a file of the build (0x18 bytes, the list at +8: the same bytes as a OneStringNode) */
    struct FileNode {
        char *name;                 /* +0x00 */
        uint32_t directoryIndex;    /* +0x04: the directory's index, -1 at the root */
        uint32_t flags;             /* +0x08: bit 0 packed (root flag 4), bit 1 encrypted (root flag 8) */
        uint32_t size;              /* +0x0C: the size from the find data */
        TwoStringNode *source;      /* +0x10: the source descriptor of the scan that found it */
        FileNode *next;             /* +0x14 */
    };
    struct OneStringNode { char *string; uint32_t unknown[4]; OneStringNode *next; };
    /* 0x59cc20 (thiscall, no arguments, plain ret): frees the three lists, each node's strings before the node */
    void ReleaseNodeLists();
    /* 0x59bfa0 (thiscall, four stack arguments: libraryPath, comment, flags, readSize; ret 0x10): builds the library file from
     * the roots (the three-string list at +0): the directories and files are collected per root into the lists at +4 and +8, the
     * comment (a file path when bit 0 of flags is set) is written first, then the file data and the tables. Returns 0, or the
     * result code of the build (1 no roots, 2 cancelled, 3 create failed, 4 duplicate name, 5 or 6 a failed file write).
     * Not called by S4_Main.exe (no reference to 0x59bfa0 in the image). Defined in CLibraryArchive_BuildLibrary.cpp. */
    int BuildLibrary(const char *libraryPath, const char *comment, uint32_t flags, uint32_t readSize);
    /* 0x59be30 (thiscall, four stack arguments: rootPath, flags, fileMask, prefix; ret 0x10): appends a root (a ThreeStringNode,
     * 0x14 bytes) to the list at +0. The root path loses a trailing backslash; a null mask becomes "*"; a null prefix stays null.
     * An empty root path returns before the append (the node is leaked, as in the original). Not called by S4_Main.exe (no call
     * or absolute reference to 0x59be30 in the image). Defined in CLibraryArchive_AddRoot_Sweep7.cpp. */
    void AddRoot(const char *rootPath, uint32_t flags, const char *fileMask, const char *prefix);
    /* 0x59ce80 (thiscall, four stack arguments, ret 0x10): packs the whole source file into a buffer (encrypted when the low
     * byte of `encrypt` is set), stores the record checksum in *checksum and writes the packed bytes to dest. Returns the
     * packed size, or 0 when the read or the write is short (the buffers are then left allocated). The object is not read. */
    uint32_t PackToHandle(void *dest, void *src, uint32_t *checksum, uint32_t encrypt);
    /* 0x59ccf0 (thiscall, four stack arguments, ret 0x10): opens path for reading; with bit 0 of state->flags the file is
     * packed to dest (bit 1 encrypts), else it is copied in reads of readSize bytes. Returns 0, 5 (short write) or 6 (open or
     * pack failure). */
    int WriteFileRecord(const char *path, void *dest, uint32_t readSize, io::archive::SArchiveWriteState *state);

    ThreeStringNode *threeStringNodes; /* +0x00 */
    TwoStringNode *twoStringNodes;     /* +0x04 */
    OneStringNode *oneStringNodes;     /* +0x08 */
    uint32_t nextKey;      /* +0x0C: the next key (-1: none yet) */
    uint32_t openLimit;    /* +0x10 */
    uint32_t libCount;     /* +0x14 */
    uint32_t libCap;       /* +0x18 */
    uint32_t dirCap;       /* +0x1C */
    uint32_t dirCount;     /* +0x20 */
    io::archive::SArchiveOpen *buckets[100]; /* +0x24: the open files by key % 100 */
    io::archive::SArchiveSlot *slotOldest;  /* +0x1B4: the slot reused by the next open */
    io::archive::SArchiveSlot *slotNewest;  /* +0x1B8 */
    io::archive::SArchiveLib *libs;     /* +0x1BC */
    io::archive::SArchiveDir *dirs;     /* +0x1C0 */
    uint32_t dirFlags;     /* +0x1C4: bit 0 = directories sorted */
};
static_assert(sizeof(CLibraryArchive) == 0x1C8, "the storage of CLibraryArchive::Instance()");

/* hook entry points (thiscall, the object in ECX) */
int CC_THISCALL S4R_CLibraryArchive_Mount(io::archive::CLibraryArchive *self, const char *name, uint32_t unused);
io::archive::CLibraryArchive *CC_THISCALL S4R_CLibraryArchive_Init(io::archive::CLibraryArchive *self, int32_t slotCount);
void CC_THISCALL S4R_CLibraryArchive_CloseAll(io::archive::CLibraryArchive *self);
void CC_THISCALL S4R_CLibraryArchive_ClearTables(io::archive::CLibraryArchive *self);
void CC_THISCALL S4R_CLibraryArchive_ReleaseNodeLists(io::archive::CLibraryArchive *self);
io::archive::SArchiveDir *CC_THISCALL S4R_CLibraryArchive_AddDir(io::archive::CLibraryArchive *self, const char *name);
void CC_THISCALL S4R_CLibraryArchive_InsertFile(io::archive::CLibraryArchive *self, io::archive::SArchiveDir *dir, const char *name, const io::archive::SArchiveRecord *rec, uint32_t id, uint16_t flags);
void CC_THISCALL S4R_CLibraryArchive_Finish(io::archive::CLibraryArchive *self);
int CC_THISCALL S4R_CLibraryArchive_OpenFile(io::archive::CLibraryArchive *self, const char *name, uint32_t size);
int CC_THISCALL S4R_CLibraryArchive_OpenLibrary(io::archive::CLibraryArchive *self, int32_t index);
void CC_THISCALL S4R_CLibraryArchive_MoveSlotToNewest(io::archive::CLibraryArchive *self, io::archive::SArchiveSlot *slot); /* 0x59DEC0 */
int CC_THISCALL S4R_CLibraryArchive_ReadKey(io::archive::CLibraryArchive *self, uint32_t key, void *dst, uint32_t size);
int CC_THISCALL S4R_CLibraryArchive_SizeKey(io::archive::CLibraryArchive *self, uint32_t key);
int CC_THISCALL S4R_CLibraryArchive_ReadEntry(io::archive::CLibraryArchive *self, uint32_t key, void *dst, uint32_t checksum, uint32_t rawRead);
void CC_THISCALL S4R_CLibraryArchive_CloseKey(io::archive::CLibraryArchive *self, uint32_t key);
int CC_THISCALL S4R_CLibraryArchive_SeekKey(io::archive::CLibraryArchive *self, uint32_t key, int32_t offset, int32_t whence);
uint8_t *CC_THISCALL S4R_CLibraryArchive_MapKey(io::archive::CLibraryArchive *self, uint32_t key);
void CC_THISCALL S4R_CLibraryArchive_UnmapView(io::archive::CLibraryArchive *self, uint8_t *p);
bool CC_THISCALL S4R_CLibraryArchive_HasFile(io::archive::CLibraryArchive *self, const char *name);
int CC_THISCALL S4R_CLibraryArchive_SizeFile(io::archive::CLibraryArchive *self, const char *name); /* 0x59e630 */
bool CC_THISCALL S4R_CLibraryArchive_SplitName(io::archive::CLibraryArchive *self, const char *name, char *dirBuf, char *fileBuf);
io::archive::SArchiveDir *CC_THISCALL S4R_CLibraryArchive_FindDir(io::archive::CLibraryArchive *self, const char *name);
io::archive::SArchiveOpen *CC_THISCALL S4R_CLibraryArchive_FindOpen(io::archive::CLibraryArchive *self, uint32_t key);
uint32_t CC_THISCALL S4R_CLibraryArchive_PackToHandle(io::archive::CLibraryArchive *self, void *dest, void *src, uint32_t *checksum, uint32_t encrypt); /* 0x59ce80 */
int CC_THISCALL S4R_CLibraryArchive_WriteFileRecord(io::archive::CLibraryArchive *self, const char *path, void *dest, uint32_t readSize, io::archive::SArchiveWriteState *state); /* 0x59ccf0 */
int CC_THISCALL S4R_CLibraryArchive_BuildLibrary(io::archive::CLibraryArchive *self, const char *libraryPath, const char *comment, uint32_t flags, uint32_t readSize); /* 0x59bfa0 */
/* 0x59dae0: the file of that name in the directory (stdcall, the hook entry point too) */
io::archive::SArchiveFile *CC_STDCALL S4R_ArchiveFindFile(const char *name, io::archive::SArchiveDir *dir);

}
}

#endif

void CC_THISCALL S4R_CLibraryArchive_AddRoot(io::archive::CLibraryArchive *self, const char *rootPath, uint32_t flags, const char *fileMask, const char *prefix); /* 0x59be30 */

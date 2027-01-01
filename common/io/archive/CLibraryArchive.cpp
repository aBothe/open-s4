/**
 * @file CLibraryArchive.cpp
 * @brief io::archive (class CLibraryArchive, guessed name, the archive object at 0xA32D10)
 * @details
 *   the library archive of game.lib and gfx.lib: Mount (0x59CF60) adds a library and reads its table, then calls AddDir, InsertFile and Finish (0x59D470); OpenFile (0x59E010) finds a file and creates its key node; ReadKey (0x59E180) reads a file: a plain file is read from its library at its offset, a packed file is decoded once into its entry (the per-file read 0x59DB70 is ReadEntry) and copied from there. Rebuilt and hooked: Mount, AddDir (0x59D820), InsertFile (0x59D940; the library index is the fourth argument, the found-entry flag the fifth), Finish, OpenFile, the lookups FindDir (0x59D780; NULL is the root), the file lookup (0x59DAE0), the key lookup FindOpen (0x59DFE0), the library open OpenLibrary (0x59DD60) with the slot cache (MoveSlotToNewest, 0x59DEC0), and ReadKey. Deviations: with a slot limit and no free slot the original faults, the rebuild returns -1; a slot whose library index is out of range is not closed; a node with a block size (the open's flag, not set by the callers seen) returns -1 where the original reads blocks (block path not rebuilt). SizeKey (0x59E600) is rebuilt too (the unpacked size of a packed file, else the stored size). SplitName (0x59DF30) is rebuilt too. The decoder behind ReadEntry is in io/PackedDecoder.cpp. Checked: Romans 1 seed traces identical (7 of 7 lines) for the open, the lookups, the library open and the read, and the Romans 1 menu path to the mission. Also rebuilt: CloseKey (0x59E510), SeekKey (0x59E580), MapKey (0x59E6B0), UnmapView (0x59E7F0) and HasFile (0x59E8A0); the library now records its size at open (GetFileSize, used by UnmapView). The seed trace of Romans 1 does not use map or unmap (not checked by it). Still original, the last part of the archive path: the decoder for packed files, 0x59DB70 (entry) and 0x59DD00 (driver, with 0x589230 / 0x589250 / 0x589270 for its object). Mapped so far: the core loop 0x5A0CE0 (literals, length and distance codes, a 64 KB window at [ebx], the table header case at symbol 0x110), the counting step 0x5A00D0, the Shell sort 0x5A0010, the canonical code assignment at the end of 0x5A01F0, the object constructor 0x5A0C10 (table 0x448 bytes at +0x8, window position 0x1000 at +0x4) and its allocation 0x59FFD0 / free 0x5A0000, and the data tables 0x667260 (default 274 entries), 0x667E48 (extra bits and bases), 0x6675C8 / 0x6675CC (9-bit tables). Not confirmed: the bit order of the header (16 unary-coded first codes at 0x5A0E84) and the length and distance code ranges. The compressor-side code (0x5A04F0, 0x5A0620) shares these tables.
 */

/*
 * CLibraryArchive.cpp - the library archive object (game.lib, gfx.lib); see CLibraryArchive.hpp.
 * The helpers keep the original's behaviour, including the order of the allocations and the disk check.
 */
#include "io/archive/CLibraryArchive.hpp"
#include "io/RecordChecksum.hpp"
#include "io/Cipher.hpp"        /* S4R_ArchiveDecrypt */
#include "io/PackedDecoder.hpp" /* S4R_PackedDecodeDriver */
#include "util/GameHeap.hpp"
#include "Win32Imports.h"
#include "msvc6_crt.h"
#include "util/BoundedText.hpp"

using io::archive::CLibraryArchive;

static_assert(sizeof(io::archive::SArchiveRecord) == 0x18, "record size");
static_assert(sizeof(io::archive::SArchiveDir) == 0x10, "directory size");
static_assert(sizeof(io::archive::SArchiveFile) == 0x20, "file size");
static_assert(sizeof(io::archive::SArchiveLib) == 0x18, "library size");
static_assert(__builtin_offsetof(io::archive::SArchiveRecord, dirIndex) == 0x0C, "record layout");
static_assert(__builtin_offsetof(io::archive::SArchiveRecord, flags) == 0x10, "record layout");
static_assert(__builtin_offsetof(io::archive::SArchiveDir, files) == 0x0C, "directory layout");
static_assert(__builtin_offsetof(io::archive::SArchiveFile, index) == 0x14, "file layout");
static_assert(__builtin_offsetof(io::archive::CLibraryArchive, libCount) == 0x14, "archive layout");
static_assert(__builtin_offsetof(io::archive::CLibraryArchive, dirCap) == 0x1C, "archive layout");
static_assert(__builtin_offsetof(io::archive::CLibraryArchive, dirCount) == 0x20, "archive layout");
static_assert(__builtin_offsetof(io::archive::CLibraryArchive, libs) == 0x1BC, "archive layout");
static_assert(__builtin_offsetof(io::archive::CLibraryArchive, dirs) == 0x1C0, "archive layout");
static_assert(__builtin_offsetof(io::archive::CLibraryArchive, dirFlags) == 0x1C4, "archive layout");
static_assert(__builtin_offsetof(io::archive::CLibraryArchive, nextKey) == 0x0C, "archive layout");
static_assert(__builtin_offsetof(io::archive::CLibraryArchive, buckets) == 0x24, "archive layout");
static_assert(__builtin_offsetof(io::archive::CLibraryArchive, slotOldest) == 0x1B4, "archive layout");
static_assert(sizeof(io::archive::SArchiveOpen) == 0x1C, "open node size");

namespace io {
namespace archive {


/* the game's import table entries the original calls (the same functions) */

static void *AllocZeroed(size_t n)
{
    unsigned char *p = (unsigned char *)::operator new(n);
    if (p)
        for (size_t i = 0; i < n; i++)
            p[i] = 0;
    return p;
}

/* a copy of a name; NULL gives an empty string (as the original) */
static char *DupName(const char *s)
{
    size_t n = 1;
    if (s)
        for (const char *p = s; *p; p++)
            n++;
    char *d = (char *)::operator new(n);
    if (!s) {
        d[0] = 0;
        return d;
    }
    for (size_t i = 0; i < n; i++)
        d[i] = s[i];
    return d;
}

static int CC_CDECL CompareDirs(const void *a, const void *b)
{
    return crt_stricmp(((const SArchiveDir *)a)->name, ((const SArchiveDir *)b)->name);
}

static int CC_CDECL CompareFiles(const void *a, const void *b)
{
    return crt_stricmp(((const SArchiveFile *)a)->name, ((const SArchiveFile *)b)->name);
}

/* the header of the file table (0x18 bytes, at the offset the last dword of the library gives) */
struct STableHeader {
    uint32_t reserved0;    /* +0x00 */
    uint32_t block;        /* +0x04: must be 0x1000 */
    uint32_t dirBytes;     /* +0x08: size of the directory names */
    uint32_t dirCount;     /* +0x0C */
    uint32_t fileBytes;    /* +0x10: size of the file names */
    uint32_t fileCount;    /* +0x14: number of records */
};

/* 0x59cf60: the library is added to the list, and its table is read: the directories, then the files of the records */
int CLibraryArchive::Mount(const char *name, uint32_t)
{
    void *h = winapi::kernel32::CreateFileA(name, 0x80000000u, 1, 0, 3, 0x80, 0);
    if (h == (void *)-1)
        return 6;
    if (libCount == libCap) {
        uint32_t newCap = libCap + 8;
        SArchiveLib *arr = (SArchiveLib *)AllocZeroed(newCap * sizeof(SArchiveLib));
        if (libs && arr)
            crt_memmove(arr, libs, libCap * sizeof(SArchiveLib));
        if (libs)
            ::operator delete(libs);
        libs = arr;
        libCap = newCap;
    }
    uint32_t libIndex = libCount;
    libCount++;
    libs[libIndex].name = DupName(name);

    int ret = 6;
    bool closed = false;
    uint8_t *blobA = 0, *blobB = 0;
    SArchiveRecord *recs = 0;
    char **dirNames = 0, **fileNames = 0;
    STableHeader hdr = { 0, 0, 0, 0, 0, 0 };
    uint32_t tableOff = 0, got = 0;

    /* the offset of the table is the last dword of the library */
    if (winapi::kernel32::SetFilePointer(h, -4, 0, 2) == 0xFFFFFFFFu) goto fail;
    if (!winapi::kernel32::ReadFile(h, &tableOff, 4, &got, 0)) goto fail;
    if (winapi::kernel32::SetFilePointer(h, (int32_t)tableOff, 0, 0) == 0xFFFFFFFFu) goto fail;
    if (!winapi::kernel32::ReadFile(h, &hdr, sizeof hdr, &got, 0)) goto fail;
    if (hdr.block != 0x1000) { ret = 7; goto fail; }

    blobA = (uint8_t *)AllocZeroed(hdr.dirBytes);
    if (!winapi::kernel32::ReadFile(h, blobA, hdr.dirBytes, &got, 0) || got != hdr.dirBytes) goto fail;
    blobB = (uint8_t *)AllocZeroed(hdr.fileBytes);
    if (!winapi::kernel32::ReadFile(h, blobB, hdr.fileBytes, &got, 0) || got != hdr.fileBytes) goto fail;
    recs = (SArchiveRecord *)AllocZeroed(hdr.fileCount * sizeof(SArchiveRecord));
    if (!winapi::kernel32::ReadFile(h, recs, hdr.fileCount * sizeof(SArchiveRecord), &got, 0) || got != hdr.fileCount * sizeof(SArchiveRecord)) goto fail;

    /* the names are NUL-terminated strings in their blobs */
    dirNames = (char **)AllocZeroed(hdr.dirCount * sizeof(char *));
    {
        char *p = (char *)blobA;
        for (uint32_t i = 0; i < hdr.dirCount; i++) {
            dirNames[i] = p;
            while (*p) p++;
            p++;
        }
    }
    fileNames = (char **)AllocZeroed(hdr.fileCount * sizeof(char *));
    {
        char *p = (char *)blobB;
        for (uint32_t i = 0; i < hdr.fileCount; i++) {
            fileNames[i] = p;
            while (*p) p++;
            p++;
        }
    }

    /* the library's index (the count after the new library, minus one) is the library of its files */
    {
        uint32_t lib = libCount - 1;
        /* files without a directory go to the root (the directory of the empty name) */
        SArchiveDir *root = AddDir(0);
        for (uint32_t i = 0; i < hdr.fileCount; i++)
            if (recs[i].dirIndex == 0xFFFF)
                InsertFile(root, fileNames[i], &recs[i], lib, 0);
        for (uint32_t d = 0; d < hdr.dirCount; d++) {
            SArchiveDir *node = AddDir(dirNames[d]);
            for (uint32_t i = 0; i < hdr.fileCount; i++)
                if (recs[i].dirIndex == d)
                    InsertFile(node, fileNames[i], &recs[i], lib, 0);
        }
    }

    winapi::kernel32::CloseHandle(h);
    closed = true;
    Finish();
    ret = 1;

fail:
    if (!closed)
        winapi::kernel32::CloseHandle(h);
    if (dirNames) ::operator delete(dirNames);
    if (fileNames) ::operator delete(fileNames);
    if (recs) ::operator delete(recs);
    if (blobB) ::operator delete(blobB);
    if (blobA) ::operator delete(blobA);
    return ret;
}

static int CC_CDECL CompareDirKey(const void *key, const void *elem)
{
    return crt_stricmp((const char *)key, ((const SArchiveDir *)elem)->name);
}

static int CC_CDECL CompareFileKey(const void *key, const void *elem)
{
    return crt_stricmp((const char *)key, ((const SArchiveFile *)elem)->name);
}

/* 0x59d780: the directory of that name; NULL finds the root (the directory with an empty name) */
SArchiveDir *CLibraryArchive::FindDir(const char *name)
{
    if (!dirs)
        return 0;
    uint32_t n = dirCount;
    if (!name) {
        for (uint32_t i = 0; i < n; i++)
            if (dirs[i].name[0] == 0)
                return &dirs[i];
        return 0;
    }
    if (dirFlags & 1)
        return (SArchiveDir *)crt_bsearch(name, dirs, n, sizeof(SArchiveDir), CompareDirKey);
    for (uint32_t i = 0; i < n; i++)
        if (crt_stricmp(name, dirs[i].name) == 0)
            return &dirs[i];
    return 0;
}

/* 0x59dae0: the file of that name in the directory (sorted: bsearch; else a linear search) */
SArchiveFile *CC_STDCALL S4R_ArchiveFindFile(const char *name, SArchiveDir *dir)
{
    SArchiveFile *files = dir->files;
    if (!files)
        return 0;
    uint32_t n = (uint16_t)dir->count;
    if (dir->flags & 1)
        return (SArchiveFile *)crt_bsearch(name, files, n, sizeof(SArchiveFile), CompareFileKey);
    for (uint32_t i = 0; i < n; i++)
        if (crt_stricmp(name, files[i].name) == 0)
            return &files[i];
    return 0;
}

/* 0x59dfe0: the bucket of key % 100 is searched */
SArchiveOpen *CLibraryArchive::FindOpen(uint32_t key)
{
    for (SArchiveOpen *n = buckets[key % 100]; n; n = n->next)
        if (n->key == key)
            return n;
    return 0;
}

/* 0x59d820 */SArchiveDir *CLibraryArchive::AddDir(const char *name)
{
    if (SArchiveDir *found = FindDir(name))
        return found;
    dirFlags &= ~1u;
    if (dirCount == dirCap) {
        uint32_t newCap = dirCap + 16;
        SArchiveDir *arr = (SArchiveDir *)AllocZeroed(newCap * sizeof(SArchiveDir));
        if (dirs && arr)
            crt_memmove(arr, dirs, dirCap * sizeof(SArchiveDir));
        if (dirs)
            ::operator delete(dirs);
        dirs = arr;
        dirCap = newCap;
    }
    SArchiveDir *d = &dirs[dirCount];
    dirCount++;
    d->name = DupName(name);
    return d;
}

/* 0x59d940: a found entry is overwritten unless `flags` has bit 0 set (then it is kept) */
void CLibraryArchive::InsertFile(SArchiveDir *dir, const char *name, const SArchiveRecord *rec, uint32_t id, uint16_t flags)
{
    SArchiveFile *f = S4R_ArchiveFindFile(name, dir);
    if (f) {
        if (flags & 1)
            return;
    } else {
        dir->flags &= (uint16_t)~1u;
        if (dir->count == dir->cap) {
            uint32_t newCap = dir->cap + 0x40;
            SArchiveFile *arr = (SArchiveFile *)AllocZeroed(newCap * sizeof(SArchiveFile));
            for (uint32_t i = 0; arr && i < newCap; i++) {
                arr[i].name = 0;
                arr[i].flags = 0;
                arr[i].index = 0xFFFF;
                arr[i].reserved = 0;
            }
            if (dir->files && arr)
                crt_memmove(arr, dir->files, (size_t)dir->cap * sizeof(SArchiveFile));
            if (dir->files)
                ::operator delete(dir->files);
            dir->files = arr;
            dir->cap = (uint16_t)newCap;
        }
        f = &dir->files[dir->count];
        dir->count++;
        f->name = DupName(name);
    }
    f->offset = rec->offset;
    f->stored = rec->stored;
    f->unpacked = rec->unpacked;
    f->index = (uint16_t)id;   /* the library (the fourth argument: the original reads it after a push) */
    f->flags = rec->flags;
    f->extra = rec->extra;

    /* a file that also exists on disk takes priority: marked 0xFFFC (the original formats the path without a size; here a longer one is cut) */
    char path[0x200];
    util::FormatText(path, "%s\\%s", dir->name, name);
    void *h = winapi::kernel32::CreateFileA(path, 0x80000000u, 1, 0, 3, 0x80, 0);
    if (h != (void *)-1) {
        f->index = 0xFFFC;
        winapi::kernel32::CloseHandle(h);
    }
}

/* 0x59d470 */
void CLibraryArchive::Finish()
{
    if (!dirs)
        return;
    if (dirCount != dirCap) {
        SArchiveDir *arr = (SArchiveDir *)AllocZeroed(dirCount * sizeof(SArchiveDir));
        if (arr)
            crt_memmove(arr, dirs, dirCount * sizeof(SArchiveDir));
        ::operator delete(dirs);
        dirs = arr;
        dirCap = dirCount;
    }
    crt_qsort(dirs, dirCount, sizeof(SArchiveDir), CompareDirs);
    dirFlags |= 1u;
    for (uint32_t i = 0; i < dirCount; i++) {
        SArchiveDir *d = &dirs[i];
        if (!d->files)
            continue;
        if (d->cap != d->count) {
            SArchiveFile *arr = (SArchiveFile *)AllocZeroed(d->count * sizeof(SArchiveFile));
            if (arr)
                crt_memmove(arr, d->files, (size_t)d->count * sizeof(SArchiveFile));
            ::operator delete(d->files);
            d->files = arr;
            d->cap = d->count;
        }
        crt_qsort(d->files, d->count, sizeof(SArchiveFile), CompareFiles);
        d->flags |= 1;
    }
}

/* 0x59dec0: the slot moves to the newest end; the links are those of the original (newer at +4, older at +8) */
void CLibraryArchive::MoveSlotToNewest(SArchiveSlot *slot)
{
    if (!slot || slot == slotNewest)
        return;
    if (slot == slotOldest) {
        SArchiveSlot *nw = slot->newer;
        slotOldest = nw;
        nw->older = 0;
    } else {
        SArchiveSlot *ol = slot->older;
        ol->newer = slot->newer;
    }
    slot->newer->older = slot->older;
    slot->older = slotNewest;
    slot->newer = 0;
    slotNewest->newer = slot;
    slotNewest = slot;
}

/* 0x59dd60: a library that is open gives its handle (its slot moves to the newest end); otherwise the oldest slot is
 * reused: its library is closed, and the library is opened with the file name of the library */
int CLibraryArchive::OpenLibrary(int32_t index)
{
    if (index < 0 || (uint32_t)index >= libCount)
        return -1;
    SArchiveLib *lib = &libs[index];
    uint32_t h = lib->handle;
    if (h && h != 0xFFFFFFFFu) {
        SArchiveSlot *s = slotNewest;
        while (s && s->index != (uint32_t)index)
            s = s->older;
        MoveSlotToNewest(s);
        return (int)h;
    }
    if (openLimit != 0) {
        /* with a limit, a free slot must exist (the original faults when none does) */
        SArchiveSlot *s = slotNewest;
        while (s && s->index != 0xFFFFFFFFu)
            s = s->older;
        if (!s)
            return -1;
    }
    void *fh = winapi::kernel32::CreateFileA(lib->name, 0x80000000u, 1, 0, 3, 0x80, 0);
    if (fh == (void *)-1)
        return -1;
    lib->size = winapi::kernel32::GetFileSize(fh, 0);
    SArchiveSlot *slot = slotOldest;
    if (!slot) {
        winapi::kernel32::CloseHandle(fh);
        return -1;
    }
    /* the handle of the slot's old library is closed (not reset in the library, as the original) */
    if (slot->index < libCount)
        winapi::kernel32::CloseHandle((void *)libs[slot->index].handle);
    slot->index = (uint32_t)index;
    lib->handle = (uint32_t)fh;
    MoveSlotToNewest(slot);
    return (int)(uint32_t)fh;
}

/* 0x59db70 */
int CLibraryArchive::ReadEntry(uint32_t key, void *dst, uint32_t checksum, uint32_t rawRead)
{
    SArchiveOpen *node = FindOpen(key);
    if (!node)
        return -1;
    SArchiveFile *e = node->entry;
    int lib = OpenLibrary((int32_t)(int16_t)e->index);
    if (lib == -1)
        return -1;
    if (winapi::kernel32::SetFilePointer((void *)lib, (int32_t)e->offset, 0, 0) == 0xFFFFFFFFu)
        return -1;
    uint32_t flags = e->flags;
    if (rawRead & 1)
        flags = 0;
    uint32_t got = key; /* the original reuses the key's stack slot for the count */
    if (flags & 1) {
        uint8_t *packed = util::NewBytes<uint8_t>(e->stored);
        winapi::kernel32::ReadFile((void *)lib, packed, e->stored, &got, 0);
        if (e->stored != got) {
            util::Free(packed);
            return -1;
        }
        if (S4R_RecordChecksum(packed, e->stored) != checksum) {
            util::Free(packed);
            return -1;
        }
        unsigned r = S4R_PackedDecodeDriver((uint8_t *)dst, e->unpacked, packed, got, (flags & 2) ? 1 : 0);
        util::Free(packed);
        if (r == 0)
            return -1;
        return (int)r;
    }
    winapi::kernel32::ReadFile((void *)lib, dst, e->stored, &got, 0);
    if (flags & 2)
        S4R_ArchiveDecrypt(dst, (int)e->stored);
    return (int)got;
}

/* 0x59e180: a packed file is decoded once into its entry's buffer (ReadEntry), then copied;
 * a plain file is read from its library at its offset. A node with a block size (the open's flag, never set by the
 * callers seen) is not rebuilt: it returns -1. */
int CLibraryArchive::ReadKey(uint32_t key, void *dst, uint32_t size)
{
    SArchiveOpen *node = FindOpen(key);
    if (!node)
        return -1;
    SArchiveFile *e = node->entry;
    int lib = OpenLibrary((int32_t)e->index);
    if (lib == -1)
        return -1;
    if (e->flags & 1) {
        uint32_t remaining = e->unpacked - node->position;
        if (remaining == 0)
            return -2;
        if (remaining < size)
            return -1;
        if (!e->reserved) {
            e->reserved = (uint32_t)::operator new(e->unpacked);
            if (ReadEntry(key, (void *)e->reserved, e->extra, 0) == -1)
                return -1;
        }
        uint8_t *src = (uint8_t *)e->reserved + node->position;
        uint8_t *out = (uint8_t *)dst;
        for (uint32_t i = 0; i < size; i++)
            out[i] = src[i];
        node->position += size;
        return (int)size;
    }
    if (node->flags != 0)
        return -1;
    uint32_t remaining = e->stored - node->position;
    if (remaining > size)
        remaining = size;
    if (remaining == 0)
        return -2;
    if (winapi::kernel32::SetFilePointer((void *)lib, (int32_t)(e->offset + node->position), 0, 0) == 0xFFFFFFFFu)
        return -1;
    uint32_t got = 0;
    winapi::kernel32::ReadFile((void *)lib, dst, remaining, &got, 0);
    if (got != remaining)
        return -1;
    node->position += got;
    return (int)got;
}

/* 0x59e010: the file''s entry is found by its directory and name; the key is the next one not used in its bucket */
int CLibraryArchive::OpenFile(const char *name, uint32_t size)
{
    char dirName[0x100], fileName[0x100];
    if (!SplitName(name, dirName, fileName))
        return -1;
    SArchiveDir *dir = FindDir(dirName);
    if (!dir)
        return -1;
    SArchiveFile *f = S4R_ArchiveFindFile(fileName, dir);
    if (!f || f->index == 0xFFFC)   /* 0xFFFC: the file is on disk (the game opens the disk copy) */
        return -1;

    uint32_t key;
    for (;;) {
        key = nextKey;
        if (key == 0xFFFFFFFFu) {
            key = 0;
            nextKey = 1;
        } else {
            nextKey = key + 1;
        }
        bool used = false;
        for (SArchiveOpen *n = buckets[key % 100]; n; n = n->next)
            if (n->key == key) {
                used = true;
                break;
            }
        if (!used)
            break;
    }

    SArchiveOpen *node = (SArchiveOpen *)AllocZeroed(sizeof(SArchiveOpen));
    node->link = 0xFFFFFFFFu;
    node->key = key;
    node->entry = f;
    if ((int32_t)size > 0) {
        node->data = AllocZeroed(size);
        node->flags = (uint16_t)size;
    }
    SArchiveOpen **head = &buckets[key % 100];
    if (!*head) {
        *head = node;
    } else {
        SArchiveOpen *last = *head;
        while (last->next)
            last = last->next;
        last->next = node;
    }
    return (int)key;
}

/* 0x59e600: the size of the file (the unpacked size when it is packed) */
int CLibraryArchive::SizeKey(uint32_t key)
{
    SArchiveOpen *node = FindOpen(key);
    if (!node)
        return -1;
    SArchiveFile *e = node->entry;
    if (e->flags & 1)
        return (int)e->unpacked;
    return (int)e->stored;
}

/* 0x59df30: the path without a leading backslash is split at its last backslash. A directory part of one character or
 * less (a backslash at the start) gives the whole path as the file name and the empty directory (as the original). */
bool CLibraryArchive::SplitName(const char *name, char *dirBuf, char *fileBuf)
{
    const char *s = name;
    if (*s == '\\')
        s++;
    size_t len = strlen(s);
    memcpy(dirBuf, s, len + 1);
    int i = (int)len - 1;
    uint32_t after = 0;
    for (; i >= 0; i--) {
        if (dirBuf[i] == '\\')
            break;
        after++;
    }
    if (i < 0)
        return false;
    if (after == 0)
        return false;
    if ((int)len - (int)after > 1) {
        memcpy(fileBuf, dirBuf + i + 1, after + 1);
        dirBuf[i] = 0;
    } else {
        memcpy(fileBuf, dirBuf, len + 1);
        dirBuf[0] = 0;
    }
    return true;
}

/* 0x59e510: the open file is removed from its bucket and freed */
void CLibraryArchive::CloseKey(uint32_t key)
{
    SArchiveOpen *prev = 0;
    uint32_t b = key % 100;
    SArchiveOpen *n = buckets[b];
    while (n && n->key != key) {
        prev = n;
        n = n->next;
    }
    if (!n)
        return;
    if (!prev)
        buckets[b] = n->next;
    else
        prev->next = n->next;
    if (n->data)
        ::operator delete(n->data);
    ::operator delete(n);
}

/* 0x59e580: the read position of the file; whence 0 is the start, 1 the current position, 2 the end */
int CLibraryArchive::SeekKey(uint32_t key, int32_t offset, int32_t whence)
{
    SArchiveOpen *node = FindOpen(key);
    if (!node)
        return -1;
    SArchiveFile *e = node->entry;
    int32_t size = (int32_t)((e->flags & 1) ? e->unpacked : e->stored);
    int32_t pos = (int32_t)node->position;
    if (whence == 0)
        pos = offset;
    else if (whence == 1)
        pos = (int32_t)node->position + offset;
    else if (whence == 2)
        pos = offset + size;
    if (pos < 0)
        pos = 0;
    if (pos > size)
        pos = size;
    node->position = (uint32_t)pos;
    return pos;
}

/* 0x59e6b0: the library is mapped as a whole on the first use; the views are counted */
uint8_t *CLibraryArchive::MapKey(uint32_t key)
{
    SArchiveOpen *node = FindOpen(key);
    if (!node)
        return 0;
    SArchiveFile *e = node->entry;
    SArchiveLib *lib = &libs[e->index];
    if (lib->mapping) {
        lib->refcount++;
        return lib->view + e->offset;
    }
    int h = OpenLibrary((int32_t)e->index);
    void *map = winapi::kernel32::CreateFileMappingA((void *)h, 0, 2, 0, 0, 0);
    if (map == (void *)-1) {
        crt_printf("Unable map file . LastError was: %d", (int)winapi::kernel32::GetLastError());
        CloseKey(key);
        return 0;
    }
    void *view = winapi::kernel32::MapViewOfFile(map, 4, 0, 0, 0);
    if (!view) {
        crt_printf("Unable map view of file . LastError was: %d", (int)winapi::kernel32::GetLastError());
        winapi::kernel32::CloseHandle(map);
        CloseKey(key);
        return 0;
    }
    lib->view = (uint8_t *)view;
    lib->mapping = map;
    lib->refcount = 1;
    return lib->view + e->offset;
}

/* 0x59e7f0: the view containing the address is released; the library is unmapped at a count of zero */
void CLibraryArchive::UnmapView(uint8_t *p)
{
    for (uint32_t i = 0; i < libCount; i++) {
        SArchiveLib *lib = &libs[i];
        uint32_t base = (uint32_t)lib->view;
        if ((uint32_t)p < base || (uint32_t)p >= base + lib->size)
            continue;
        lib->refcount--;
        if (lib->refcount == 0) {
            winapi::kernel32::UnmapViewOfFile(lib->view);
            lib->view = 0;
            winapi::kernel32::CloseHandle(lib->mapping);
            lib->mapping = 0;
            return;
        }
    }
}

/* 0x59e8a0: a file of the archive that is not on disk (index 0xFFFC is the disk copy) */
bool CLibraryArchive::HasFile(const char *name)
{
    char dirName[0x100], fileName[0x100];
    if (!SplitName(name, dirName, fileName))
        return false;
    SArchiveDir *dir = FindDir(dirName);
    if (!dir)
        return false;
    SArchiveFile *f = S4R_ArchiveFindFile(fileName, dir);
    if (!f || f->index == 0xFFFC)
        return false;
    return true;
}

/* 0x59e630: the size of the file of that path (the unpacked size when it is packed); -1 when the path is not in the
 * archive or the file is on disk. The original frame holds two 0x104-byte name buffers (0x208 bytes). */
int CLibraryArchive::SizeFile(const char *name)
{
    char dirName[0x104], fileName[0x104];
    if (!SplitName(name, dirName, fileName))
        return -1;
    SArchiveDir *dir = FindDir(dirName);
    if (!dir)
        return -1;
    SArchiveFile *f = S4R_ArchiveFindFile(fileName, dir);
    if (!f || f->index == 0xFFFC)
        return -1;
    if (f->flags & 1)
        return (int)f->unpacked;
    return (int)f->stored;
}

/* hook entry points */int CC_THISCALL S4R_CLibraryArchive_Mount(CLibraryArchive *self, const char *name, uint32_t unused) { return self->Mount(name, unused); }
SArchiveDir *CC_THISCALL S4R_CLibraryArchive_AddDir(CLibraryArchive *self, const char *name) { return self->AddDir(name); }
void CC_THISCALL S4R_CLibraryArchive_InsertFile(CLibraryArchive *self, SArchiveDir *dir, const char *name, const SArchiveRecord *rec, uint32_t id, uint16_t flags)
{
    self->InsertFile(dir, name, rec, id, flags);
}
void CC_THISCALL S4R_CLibraryArchive_Finish(CLibraryArchive *self) { self->Finish(); }
void CC_THISCALL S4R_CLibraryArchive_MoveSlotToNewest(CLibraryArchive *self, SArchiveSlot *slot) { self->MoveSlotToNewest(slot); }
int CC_THISCALL S4R_CLibraryArchive_OpenLibrary(CLibraryArchive *self, int32_t index) { return self->OpenLibrary(index); }
int CC_THISCALL S4R_CLibraryArchive_ReadKey(CLibraryArchive *self, uint32_t key, void *dst, uint32_t size) { return self->ReadKey(key, dst, size); }
int CC_THISCALL S4R_CLibraryArchive_SizeKey(CLibraryArchive *self, uint32_t key) { return self->SizeKey(key); }
int CC_THISCALL S4R_CLibraryArchive_ReadEntry(CLibraryArchive *self, uint32_t key, void *dst, uint32_t checksum, uint32_t rawRead)
{
    int r = self->ReadEntry(key, dst, checksum, rawRead);
    S4R_NO_TAIL_JUMP();
    return r;
}
void CC_THISCALL S4R_CLibraryArchive_CloseKey(CLibraryArchive *self, uint32_t key) { self->CloseKey(key); }
int CC_THISCALL S4R_CLibraryArchive_SeekKey(CLibraryArchive *self, uint32_t key, int32_t offset, int32_t whence) { return self->SeekKey(key, offset, whence); }
uint8_t *CC_THISCALL S4R_CLibraryArchive_MapKey(CLibraryArchive *self, uint32_t key) { return self->MapKey(key); }
void CC_THISCALL S4R_CLibraryArchive_UnmapView(CLibraryArchive *self, uint8_t *p) { self->UnmapView(p); }
bool CC_THISCALL S4R_CLibraryArchive_HasFile(CLibraryArchive *self, const char *name) { return self->HasFile(name); }
int CC_THISCALL S4R_CLibraryArchive_SizeFile(CLibraryArchive *self, const char *name) { return self->SizeFile(name); }
bool CC_THISCALL S4R_CLibraryArchive_SplitName(CLibraryArchive *self, const char *name, char *dirBuf, char *fileBuf) { return self->SplitName(name, dirBuf, fileBuf); }
SArchiveDir *CC_THISCALL S4R_CLibraryArchive_FindDir(CLibraryArchive *self, const char *name) { return self->FindDir(name); }
SArchiveOpen *CC_THISCALL S4R_CLibraryArchive_FindOpen(CLibraryArchive *self, uint32_t key) { return self->FindOpen(key); }
int CC_THISCALL S4R_CLibraryArchive_OpenFile(CLibraryArchive *self, const char *name, uint32_t size) { return self->OpenFile(name, size); }

}
}

/*
 * CLibraryArchive.cpp - the library archive object (game.lib, gfx.lib); see CLibraryArchive.hpp.
 * The helpers keep the original's behaviour, including the order of the allocations and the disk check.
 */
#include "s4.h"
#include "io/archive/CLibraryArchive.hpp"

static_assert(sizeof(io::archive::SArchiveRecord) == 0x18, "record size");
static_assert(sizeof(io::archive::SArchiveDir) == 0x10, "directory size");
static_assert(sizeof(io::archive::SArchiveFile) == 0x20, "file size");
static_assert(__builtin_offsetof(io::archive::SArchiveDir, files) == 0x0C, "directory layout");
static_assert(__builtin_offsetof(io::archive::SArchiveFile, index) == 0x14, "file layout");
static_assert(__builtin_offsetof(io::archive::CLibraryArchive, dirCap) == 0x1C, "archive layout");
static_assert(__builtin_offsetof(io::archive::CLibraryArchive, dirCount) == 0x20, "archive layout");
static_assert(__builtin_offsetof(io::archive::CLibraryArchive, dirs) == 0x1C0, "archive layout");
static_assert(__builtin_offsetof(io::archive::CLibraryArchive, dirFlags) == 0x1C4, "archive layout");

namespace io {
namespace archive {

/* still original: find a directory (thiscall, ret 4) and a file (stdcall, ret 8: name, directory) */
#define FUN_0059D780_ArchiveFindDir ((SArchiveDir *(CC_THISCALL *)(CLibraryArchive *, const char *))0x0059D780)
#define FUN_0059DAE0_ArchiveFindFile ((SArchiveFile *(CC_STDCALL *)(const char *, SArchiveDir *))0x0059DAE0)

/* the game's import table entries the original calls (the same functions) */
#define LIB_qsort      ((void (CC_CDECL *)(void *, size_t, size_t, int (CC_CDECL *)(const void *, const void *)))IAT_PTR(0x005C16B0))
#define LIB_memmove    ((void *(CC_CDECL *)(void *, const void *, size_t))IAT_PTR(0x005C1718))
#define LIB_CreateFileA ((void *(CC_STDCALL *)(const char *, uint32_t, uint32_t, void *, uint32_t, uint32_t, void *))IAT_PTR(0x005C1314))
#define LIB_CloseHandle ((int (CC_STDCALL *)(void *))IAT_PTR(0x005C1310))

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

/* 0x59d820 */
SArchiveDir *CLibraryArchive::AddDir(const char *name)
{
    if (SArchiveDir *found = FUN_0059D780_ArchiveFindDir(this, name))
        return found;
    dirFlags &= ~1u;
    if (dirCount == dirCap) {
        uint32_t newCap = dirCap + 16;
        SArchiveDir *arr = (SArchiveDir *)AllocZeroed(newCap * sizeof(SArchiveDir));
        if (dirs && arr)
            LIB_memmove(arr, dirs, dirCap * sizeof(SArchiveDir));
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

/* 0x59d940: a found entry is overwritten unless `index` has bit 0 set (then it is kept) */
void CLibraryArchive::InsertFile(SArchiveDir *dir, const char *name, const SArchiveRecord *rec, uint32_t id, uint16_t flags)
{
    SArchiveFile *f = FUN_0059DAE0_ArchiveFindFile(name, dir);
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
                LIB_memmove(arr, dir->files, (size_t)dir->cap * sizeof(SArchiveFile));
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
    f->index = (uint16_t)id;   /* the fourth argument: the library (the original reads it after a push) */
    f->flags = rec->flags;
    f->extra = rec->extra;

    /* a file that also exists on disk takes priority: marked 0xFFFC (bug of the original kept: sprintf without a size) */
    char path[0x200];
    crt_sprintf(path, "%s\\%s", dir->name, name);
    void *h = LIB_CreateFileA(path, 0x80000000u, 1, 0, 3, 0x80, 0);
    if (h != (void *)-1) {
        f->index = 0xFFFC;
        LIB_CloseHandle(h);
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
            LIB_memmove(arr, dirs, dirCount * sizeof(SArchiveDir));
        ::operator delete(dirs);
        dirs = arr;
        dirCap = dirCount;
    }
    LIB_qsort(dirs, dirCount, sizeof(SArchiveDir), CompareDirs);
    dirFlags |= 1u;
    for (uint32_t i = 0; i < dirCount; i++) {
        SArchiveDir *d = &dirs[i];
        if (!d->files)
            continue;
        if (d->cap != d->count) {
            SArchiveFile *arr = (SArchiveFile *)AllocZeroed(d->count * sizeof(SArchiveFile));
            if (arr)
                LIB_memmove(arr, d->files, (size_t)d->count * sizeof(SArchiveFile));
            ::operator delete(d->files);
            d->files = arr;
            d->cap = d->count;
        }
        LIB_qsort(d->files, d->count, sizeof(SArchiveFile), CompareFiles);
        d->flags |= 1;
    }
}

/* hook entry points */
SArchiveDir *CC_THISCALL S4R_CLibraryArchive_AddDir(CLibraryArchive *self, const char *name) { return self->AddDir(name); }
void CC_THISCALL S4R_CLibraryArchive_InsertFile(CLibraryArchive *self, SArchiveDir *dir, const char *name, const SArchiveRecord *rec, uint32_t id, uint16_t flags)
{
    self->InsertFile(dir, name, rec, id, flags);
}
void CC_THISCALL S4R_CLibraryArchive_Finish(CLibraryArchive *self) { self->Finish(); }

}

}

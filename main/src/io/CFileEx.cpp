/**
 * @file CFileEx.cpp
 * @brief CFile, CFileEx
 * @details
 *   BaseLib's CFileEx (..\BaseLib\Include\FileEx.h): CFile + virtual base IFileEx; reads from disk or the
 */

/*
 * CFileEx.cpp - BaseLib's CFileEx (..\BaseLib\Include\FileEx.h): CFile + virtual base IFileEx; reads from disk or the
 * game's archive, can memory-map a file (see CFile.cpp for the common notes)
 */
#include "s4.h"
#include "io/FileCommon.hpp"
#include "io/archive/CLibraryArchive.hpp"
#include "io/CFile.hpp"
#include "io/CFileEx.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"

using io::CFile;
using io::CFileEx;
using io::MsvcFile;
using msvc6::MsvcString;

/* ------------------------------------------------------------------------ */
/* CFileEx (this = the IFileEx subobject at +0x50)                          */
/* ------------------------------------------------------------------------ */

static inline CFileEx *FX(void *base) { return (CFileEx *)((char *)base - 0x50); }

/* the members of CFileEx, by name */
#define FX_ARCHIVE(f) ((f)->flag38)  /* opened from the archive */
#define FX_MAPPED(f)  ((f)->flag39)  /* memory-mapped */
#define FX_POS(f)     ((f)->field34) /* read position in a mapped file */
#define FX_HANDLE(f)  ((f)->field3c) /* archive handle */
#define FX_SIZE(f)    ((f)->field40) /* size of an archive or mapped file */
#define FX_MAPPING(f) ((f)->field44) /* file mapping handle */
#define FX_VIEW(f)    ((f)->field48) /* mapped data */

/* 0x58A210: BaseLib's error trace "DEBUGLIB Error (Line %ld, MsvcFile '%s'): " + message, at level 2 */
extern "C" void CC_CDECL S4R_FileTrace(const char *format, const char *file, int line, ...)
{
    char buf[0x100];
    crt_sprintf(buf, "DEBUGLIB Error (Line %ld, MsvcFile '%s'): ", line, file);
    va_list args;
    va_start(args, line);
    /* bug of the original kept: the message is written to the start of the buffer, over the prefix */
    crt_vsprintf(buf, format, args);
    va_end(args);
    BBSupportTracePrint(2, buf);
}

/* 0x589F90: IFileEx::Open(name, mode, map, file, line): with map, MapFile (virtual); else fopen,
 * and when that fails the archive */
void CC_THISCALL S4R_CFileEx_OpenC(void *base, const char *name, int mode, bool map, const char *file, int line)
{
    CFileEx *f    = FX(base);
    FX_ARCHIVE(f) = 0;
    if (map) {
        void *vb = (char *)&f->vbptr + f->vbptr[1];
        ((bool (CC_THISCALL *)(void *, const char *, const char *, int))VFUNC(vb, 2))(vb, name, file, line);
        return;
    }
    char modeText[8];
    ModeString(&f->file, (unsigned)mode, modeText);
    MsvcFile *fp          = TrackedFopen(name, modeText, file, line);
    FileFp(&f->file)  = fp;
    if (fp)
        return;
    int h          = io::archive::S4R_CLibraryArchive_OpenFile(&io::archive::CLibraryArchive::Instance(), name, 0);
    FX_HANDLE(f)   = h;
    if (h == -1)
        ThrowFileException(io::FileExceptionCause::NotFound, name);
    FX_ARCHIVE(f) = 1;
    FX_SIZE(f)    = io::archive::S4R_CLibraryArchive_SizeKey(&io::archive::CLibraryArchive::Instance(), FX_HANDLE(f));
}

/* 0x589F50: IFileEx::Open(const std::string &name, ...) through the virtual Open(const char *) */
void CC_THISCALL S4R_CFileEx_Open(void *base, const MsvcString *name, int mode, bool map, const char *file, int line)
{
    CFileEx *f = FX(base);
    void    *vb = (char *)&f->vbptr + f->vbptr[1];
    ((void (CC_THISCALL *)(void *, const char *, int, bool, const char *, int))VFUNC(vb, 0))(vb, name->CStr(), mode, map,
                                                                                            file, line);
}

/* 0x58A0E0: read count elements of size bytes; returns the number of elements read */
int CC_THISCALL S4R_CFileEx_Read(void *base, void *buf, int size, int count, const char *file, int line)
{
    CFileEx *f     = FX(base);
    int      bytes = size * count;
    if (FX_MAPPED(f)) {
        int pos = FX_POS(f);
        if (pos + bytes > FX_SIZE(f)) {
            S4R_FileTrace("CFileEx::Read : Read in filemapping exceeds map size. Offset %d, to read %d, size %d ", file,
                          line, pos, bytes, FX_SIZE(f));
            pos   = FX_POS(f);
            bytes = FX_SIZE(f) - pos;
            count = bytes / size;
        }
        memcpy(buf, (uint8_t *)FX_VIEW(f) + pos, (unsigned)bytes);
        FX_POS(f) += bytes;
        /* bug of the original kept: a mapped file goes on to the reads below as well (the archive
         * through a handle MapFile has closed, a file from disk through the NULL FILE*) */
    }
    if (!FX_ARCHIVE(f))
        return (int)S4R_CFile_Read(&f->file, buf, size, count, file, line);
    int got = io::archive::S4R_CLibraryArchive_ReadKey(&io::archive::CLibraryArchive::Instance(), FX_HANDLE(f), buf, bytes);
    if (got == -1)
        ThrowFileException(io::FileExceptionCause::ReadError, NULL);
    if (got != bytes)
        count = got / size;
    return count;
}

/* 0x58A270: write; nothing for a file from the archive or a mapped one */
size_t CC_THISCALL S4R_CFileEx_Write(void *base, const void *buf, size_t size, size_t count, const char *file, int line)
{
    CFileEx *f = FX(base);
    if (FX_ARCHIVE(f) || FX_MAPPED(f))
        return 0;
    return S4R_CFile_Write(&f->file, buf, size, count, file, line);
}

/* 0x58A2B0: the size (this = the CFileEx) */
long CC_THISCALL S4R_CFileEx_GetSize(CFileEx *f)
{
    if (!FX_ARCHIVE(f) && !FX_MAPPED(f))
        return S4R_CFile_GetSize(&f->file);
    return FX_SIZE(f);
}

/* 0x58A2D0: close */
int CC_THISCALL S4R_CFileEx_Close(void *base, const char *file, int line)
{
    CFileEx *f = FX(base);
    if (FX_ARCHIVE(f)) {
        /* the archive flag and handle stay set */
        if (FX_MAPPED(f)) {
            io::archive::S4R_CLibraryArchive_UnmapView(&io::archive::CLibraryArchive::Instance(), (uint8_t *)FX_VIEW(f));
            FX_VIEW(f)   = 0;
            FX_MAPPED(f) = 0;
        } else {
            io::archive::S4R_CLibraryArchive_CloseKey(&io::archive::CLibraryArchive::Instance(), FX_HANDLE(f));
        }
        return 0;
    }
    if (FX_MAPPED(f)) {
        UnmapViewOfFile((void *)FX_VIEW(f));
        CloseHandle((HANDLE)FX_MAPPING(f));
        FX_MAPPING(f) = 0;
        FX_VIEW(f)    = 0;
        FX_MAPPED(f)  = 0;
        return 0;
    }
    return S4R_CFile_Close(&f->file, file, line);
}

/* 0x58A360: seek; in a mapped file 0 = done, 1 = error (traced) */
int CC_THISCALL S4R_CFileEx_Seek(void *base, long offset, int origin, const char *file, int line)
{
    CFileEx *f = FX(base);
    if (FX_MAPPED(f)) {
        switch (origin) {
        case SEEK_SET:
            if (offset < 0) {
                S4R_FileTrace("Negative fseek offset (%ld) with mode SEEK_SET", file, line, offset);
                return 1;
            }
            if (offset >= FX_SIZE(f)) {
                S4R_FileTrace("fseek offset (%ld) lies beyond file, mode SEEK_SET", file, line, offset);
                return 1;
            }
            FX_POS(f) = offset;
            return 0;
        case SEEK_CUR: {
            /* quirk of the original kept: the position is stored before the test, also when it fails */
            int pos   = FX_POS(f) + offset;
            FX_POS(f) = pos;
            if (pos >= FX_SIZE(f)) {
                S4R_FileTrace("fseek offset (%ld) lies beyond file, mode SEEK_CUR", file, line, pos);
                return 1;
            }
            return 0;
        }
        case SEEK_END: {
            /* bug of the original kept: the end position is size + offset - 1, one byte too early;
             * it is stored before the tests as well */
            int pos   = offset + FX_SIZE(f) - 1;
            FX_POS(f) = pos;
            if (pos < 0) {
                S4R_FileTrace("Negative fseek offset (%ld) with mode SEEK_END", file, line, pos);
                return 1;
            }
            if (pos >= FX_SIZE(f)) {
                S4R_FileTrace("fseek offset (%ld) lies beyond file, mode SEEK_END", file, line, pos);
                return 1;
            }
            return 0;
        }
        default:
            S4R_FileTrace("Unknown fseek origin (%d)", file, line, origin);
            return 1;
        }
    }
    if (FX_ARCHIVE(f))
        return io::archive::S4R_CLibraryArchive_SeekKey(&io::archive::CLibraryArchive::Instance(), FX_HANDLE(f), offset, origin);
    return S4R_CFile_Seek(&f->file, offset, origin, file, line);
}

/* 0x58A4D0: MapFile(name, file, line): map a file from disk read-only, or else from the archive */
bool CC_THISCALL S4R_CFileEx_MapFile(void *base, const char *name, const char *file, int line)
{
    CFileEx *f    = FX(base);
    FX_ARCHIVE(f) = 0;
    HANDLE h = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        int ah = io::archive::S4R_CLibraryArchive_OpenFile(&io::archive::CLibraryArchive::Instance(), name, 0);
        if (ah == -1) {
            S4R_FileTrace("CFile::MapFile can't open file `%s'", file, line, name);
            ThrowFileException(io::FileExceptionCause::NotFound, name);
        }
        FX_SIZE(f) = io::archive::S4R_CLibraryArchive_SizeKey(&io::archive::CLibraryArchive::Instance(), ah);
        FX_VIEW(f) = (int)(uintptr_t)io::archive::S4R_CLibraryArchive_MapKey(&io::archive::CLibraryArchive::Instance(), ah);
        io::archive::S4R_CLibraryArchive_CloseKey(&io::archive::CLibraryArchive::Instance(), ah);
        FX_ARCHIVE(f) = 1;
        FX_MAPPED(f)  = 1;
        return true;
    }
    FX_SIZE(f)     = (int)GetFileSize(h, NULL);
    HANDLE mapping = CreateFileMappingA(h, NULL, PAGE_READONLY, 0, 0, NULL);
    char   msg[0x80];
    /* bug of the original kept: CreateFileMapping returns NULL on failure, not INVALID_HANDLE_VALUE,
     * so this test never matches; a failure shows up at MapViewOfFile instead */
    if (mapping == INVALID_HANDLE_VALUE) {
        crt_snprintf(msg, sizeof msg, "Unable map file . LastError was: %d", (int)GetLastError());
        S4R_FileTrace(msg, file, line);
        CloseHandle(h);
        return false;
    }
    void *view = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
    FX_VIEW(f) = (int)(uintptr_t)view;
    if (!view) {
        crt_snprintf(msg, sizeof msg, "Unable map view of file. LastError was: %d", (int)GetLastError());
        S4R_FileTrace(msg, file, line);
        CloseHandle(mapping);
        CloseHandle(h);
        return false;
    }
    FX_MAPPING(f) = (int)(uintptr_t)mapping;
    FX_MAPPED(f)  = 1;
    CloseHandle(h);
    return true;
}

/* 0x58A6A0: the mapped data */
uint8_t *CC_THISCALL S4R_CFileEx_GetData(void *base)
{
    return (uint8_t *)FX_VIEW(FX(base));
}

/* 0x58A6B0: delete this (the scalar deleting destructor of the CFileEx, vtable slot 6) */
void CC_THISCALL S4R_CFileEx_Delete(void *base)
{
    CFileEx *f = FX(base);
    if (f)
        CppDeleteObject(f, 6);
}

/* 0x4073F0: CFileEx destructor */
void CC_THISCALL S4R_CFileEx_dtor(CFileEx *f)
{
    f->file.vptr = VTBL_CFileEx;
    int vb       = f->vbptr[1];
    *(const void **)((char *)&f->vbptr + vb) = VTBL_CFileEx_IFileEx;
    *(int *)((char *)&f->vbptr + vb - 4)     = vb - 0x20;
    S4R_CFileEx_Close((char *)f + 0x50, FILEEX_H, 0x92);
    CFile_Destroy(&f->file);
}

/* 0x4074E0 (virtual slot 6 of VTBL_CFileEx; thiscall, one stack argument: the flags; ret 4; returns f): the scalar deleting
   destructor: the destructor body (0x4073F0), then game_delete when bit 0 of the flags is set */
io::CFileEx *CC_THISCALL S4R_CFileEx_ScalarDeleting(io::CFileEx *f, uint8_t flags)
{
    S4R_CFileEx_dtor(f);
    if ((flags & 1) != 0)
        game_delete(f);
    S4R_NO_TAIL_JUMP();
    return f;
}

/* ------------------------------------------------------------------------ */
/* the vtable slots 0 to 9 of VTBL_CFileEx_IFileEx (0x5C1C68): thunks       */
/* ------------------------------------------------------------------------ */

/* the virtual base displacement of the original thunks: sub ecx, [ecx-4] (the vtordisp at +0x4C of the CFileEx) */
static inline void *CFileEx_FromIFileEx(void *self)
{
    return (char *)self - *(const int *)((char *)self - 4);
}

/* 0x4075C0 (slot 0; thiscall, ret 0x14): sub ecx,[ecx-4]; jmp 0x589F90 (the Open(char) member) */
void CC_THISCALL S4R_CFileEx_Slot0(void *self, const char *name, int mode, bool map, const char *file, int line)
{
    S4R_CFileEx_OpenC(CFileEx_FromIFileEx(self), name, mode, map, file, line);
    S4R_NO_TAIL_JUMP();
}

/* 0x4075D0 (slot 1; thiscall, ret 0x14): sub ecx,[ecx-4]; jmp 0x589F50 (the Open(std::string) member) */
void CC_THISCALL S4R_CFileEx_Slot1(void *self, const MsvcString *name, int mode, bool map, const char *file, int line)
{
    S4R_CFileEx_Open(CFileEx_FromIFileEx(self), name, mode, map, file, line);
    S4R_NO_TAIL_JUMP();
}

/* 0x4075E0 (slot 2; thiscall, ret 0xC): sub ecx,[ecx-4]; jmp 0x58A4D0 (MapFile) */
bool CC_THISCALL S4R_CFileEx_Slot2(void *self, const char *name, const char *file, int line)
{
    const bool result = S4R_CFileEx_MapFile(CFileEx_FromIFileEx(self), name, file, line);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4075F0 (slot 3; thiscall, plain ret): sub ecx,[ecx-4]; jmp 0x58A6A0 (GetData) */
uint8_t *CC_THISCALL S4R_CFileEx_Slot3(void *self)
{
    uint8_t *const result = S4R_CFileEx_GetData(CFileEx_FromIFileEx(self));
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x407600 (slot 4; thiscall, ret 0x14): sub ecx,[ecx-4]; jmp 0x58A0E0 (Read) */
int CC_THISCALL S4R_CFileEx_Slot4(void *self, void *buf, int size, int count, const char *file, int line)
{
    const int result = S4R_CFileEx_Read(CFileEx_FromIFileEx(self), buf, size, count, file, line);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x407610 (slot 5; thiscall, ret 0x14): sub ecx,[ecx-4]; jmp 0x58A270 (Write) */
size_t CC_THISCALL S4R_CFileEx_Slot5(void *self, const void *buf, size_t size, size_t count, const char *file, int line)
{
    const size_t result = S4R_CFileEx_Write(CFileEx_FromIFileEx(self), buf, size, count, file, line);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x407620 (slot 6; thiscall, ret 0x10): sub ecx,[ecx-4]; jmp 0x58A360 (Seek) */
int CC_THISCALL S4R_CFileEx_Slot6(void *self, long offset, int origin, const char *file, int line)
{
    const int result = S4R_CFileEx_Seek(CFileEx_FromIFileEx(self), offset, origin, file, line);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x407630 (slot 7; thiscall, plain ret): sub ecx,[ecx-4]; sub ecx,0x50; jmp 0x58A2B0 (GetSize, with the CFileEx itself) */
long CC_THISCALL S4R_CFileEx_Slot7(void *self)
{
    const long result = S4R_CFileEx_GetSize(FX(CFileEx_FromIFileEx(self)));
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x407640 (slot 8; thiscall, ret 8): sub ecx,[ecx-4]; jmp 0x58A2D0 (Close) */
int CC_THISCALL S4R_CFileEx_Slot8(void *self, const char *file, int line)
{
    const int result = S4R_CFileEx_Close(CFileEx_FromIFileEx(self), file, line);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x407650 (slot 9; thiscall, plain ret): sub ecx,[ecx-4]; jmp 0x58A6B0 (Delete) */
void CC_THISCALL S4R_CFileEx_Slot9(void *self)
{
    S4R_CFileEx_Delete(CFileEx_FromIFileEx(self));
    S4R_NO_TAIL_JUMP();
}

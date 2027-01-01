/**
 * @file CFileEx.cpp
 * @brief io::CFileEx: BaseLib's CFileEx (..\BaseLib\Include\FileEx.h)
 * @details
 *   CFile + virtual base IFileEx. Reads from disk or the game's archive, can memory-map a file (see CFile.cpp for the
 *   common notes).
 */

/*
 * CFileEx.cpp - io::CFileEx (..\BaseLib\Include\FileEx.h): CFile + virtual base IFileEx; reads from disk or the game's
 * archive, can memory-map a file (see CFile.cpp for the common notes)
 *
 * The members are the bodies of the original's CFileEx members. The `void *base` thunks at the end are the hook entries of the
 * original functions: they take the IFileEx subobject (at +0x50) and call the member.
 */
#include "msvc6_heap.h"
#include "util/Log.hpp"
#include "io/FileCommon.hpp"
#include "io/archive/CLibraryArchive.hpp"
#include "io/CFile.hpp"
#include "io/CFileEx.hpp"
#include "msvc6_crt.h"
#include "util/BoundedText.hpp"

using io::CFile;
using io::CFileEx;
using io::MsvcFile;
using msvc6::MsvcString;

namespace {

/* the CFileEx that an IFileEx subobject belongs to (the subobject is at +0x50 of the object) */
CFileEx *FromVirtualBase(void *base)
{
    return reinterpret_cast<CFileEx *>(static_cast<char *>(base) - 0x50);
}

} /* namespace */

/* the members of CFileEx, by name (the original's FX_* names) */
#define FX_ARCHIVE(f) ((f)->isFromArchive)
#define FX_MAPPED(f)  ((f)->isMapped)
#define FX_POS(f)     ((f)->mapPosition)
#define FX_HANDLE(f)  ((f)->archiveHandle)
#define FX_SIZE(f)    ((f)->fileSize)
#define FX_MAPPING(f) ((f)->mappingHandle)
#define FX_VIEW(f)    ((f)->mappedView)

/* 0x58A210: BaseLib's error trace "DEBUGLIB Error (Line %ld, MsvcFile '%s'): " + message, at level 2 */
extern "C" void CC_CDECL S4R_FileTrace(const char *format, const char *file, int line, ...)
{
    char buf[0x100];
    util::FormatText(buf, "DEBUGLIB Error (Line %ld, MsvcFile '%s'): ", line, file);
    va_list args;
    va_start(args, line);
    /* bug of the original kept: the message is written to the start of the buffer, over the prefix */
    util::FormatTextList(buf, format, args);
    va_end(args);
    S4R_Log("%s", buf);
}

/* 0x58A2B0 (CFileEx::GetSize; the thunk of the CFileEx vtable slot 4 and of IFileEx slot 7) */
long CC_THISCALL S4R_CFileEx_GetSize(CFileEx *f)
{
    const long result = f->CFileEx::GetSize();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4073F0: the destructor body; the CFile part is destroyed after it (its own destructor closes it again) */
CFileEx::~CFileEx()
{
    Close(FILEEX_H, 0x92);
}

/* 0x4074E0 (virtual slot 6 of the CFileEx vtable; thiscall, one stack argument: the flags; ret 4; returns f): the scalar deleting
   destructor: the destructor body (0x4073F0), then game_delete when bit 0 of the flags is set */
io::CFileEx *CC_THISCALL S4R_CFileEx_ScalarDeleting(io::CFileEx *f, uint8_t flags)
{
    f->CFileEx::~CFileEx();
    if ((flags & 1) != 0)
        game_delete(f);
    S4R_NO_TAIL_JUMP();
    return f;
}

void CC_THISCALL S4R_CFileEx_dtor(CFileEx *f)
{
    f->CFileEx::~CFileEx();
    S4R_NO_TAIL_JUMP();
}

/* 0x589F90: IFileEx::Open(name, mode, map, file, line): with map, MapFile (virtual); else fopen,
 * and when that fails the archive */
void CFileEx::OpenByName(const char *name, int mode, bool map, const char *file, int line)
{
    FX_ARCHIVE(this) = 0;
    if (map) {
        MapFile(name, file, line);
        return;
    }
    char modeText[8];
    ModeString(this, (unsigned)mode, modeText);
    MsvcFile *fp          = TrackedFopen(name, modeText, file, line);
    FileFp(this)          = fp;
    if (fp)
        return;
    int h          = io::archive::S4R_CLibraryArchive_OpenFile(&io::archive::CLibraryArchive::Instance(), name, 0);
    FX_HANDLE(this) = h;
    if (h == -1)
        ThrowFileException(io::FileExceptionCause::NotFound, name);
    FX_ARCHIVE(this) = 1;
    FX_SIZE(this)    = io::archive::S4R_CLibraryArchive_SizeKey(&io::archive::CLibraryArchive::Instance(), FX_HANDLE(this));
}

/* 0x589F50: IFileEx::Open(const std::string &name, ...) through the virtual Open(const char *) */
void CFileEx::OpenByString(const MsvcString *name, int mode, bool map, const char *file, int line)
{
    OpenByName(name->CStr(), mode, map, file, line);
}

void CC_THISCALL S4R_CFileEx_OpenC(void *base, const char *name, int mode, bool map, const char *file, int line)
{
    FromVirtualBase(base)->CFileEx::OpenByName(name, mode, map, file, line);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CFileEx_Open(void *base, const MsvcString *name, int mode, bool map, const char *file, int line)
{
    FromVirtualBase(base)->CFileEx::OpenByString(name, mode, map, file, line);
    S4R_NO_TAIL_JUMP();
}

/* 0x58A0E0: read count elements of size bytes; returns the number of elements read */
int CFileEx::Read(void *buf, int size, int count, const char *file, int line)
{
    int bytes = size * count;
    if (FX_MAPPED(this)) {
        int pos = FX_POS(this);
        if (pos + bytes > FX_SIZE(this)) {
            S4R_FileTrace("CFileEx::Read : Read in filemapping exceeds map size. Offset %d, to read %d, size %d ", file,
                          line, pos, bytes, FX_SIZE(this));
            pos   = FX_POS(this);
            bytes = FX_SIZE(this) - pos;
            count = bytes / size;
        }
        memcpy(buf, (uint8_t *)FX_VIEW(this) + pos, (unsigned)bytes);
        FX_POS(this) += bytes;
        /* bug of the original kept: a mapped file goes on to the reads below as well (the archive
         * through a handle MapFile has closed, a file from disk through the NULL FILE*) */
    }
    if (!FX_ARCHIVE(this))
        return (int)S4R_CFile_Read(this, buf, size, count, file, line);
    int got = io::archive::S4R_CLibraryArchive_ReadKey(&io::archive::CLibraryArchive::Instance(), FX_HANDLE(this), buf, bytes);
    if (got == -1)
        ThrowFileException(io::FileExceptionCause::ReadError, NULL);
    if (got != bytes)
        count = got / size;
    return count;
}

int CC_THISCALL S4R_CFileEx_Read(void *base, void *buf, int size, int count, const char *file, int line)
{
    const int result = FromVirtualBase(base)->CFileEx::Read(buf, size, count, file, line);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x58A270: write; nothing for a file from the archive or a mapped one */
size_t CFileEx::Write(const void *buf, size_t size, size_t count, const char *file, int line)
{
    if (FX_ARCHIVE(this) || FX_MAPPED(this))
        return 0;
    return S4R_CFile_Write(this, buf, size, count, file, line);
}

size_t CC_THISCALL S4R_CFileEx_Write(void *base, const void *buf, size_t size, size_t count, const char *file, int line)
{
    const size_t result = FromVirtualBase(base)->CFileEx::Write(buf, size, count, file, line);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x58A2B0: the size (this = the CFileEx) */
long CFileEx::GetSize()
{
    if (!FX_ARCHIVE(this) && !FX_MAPPED(this))
        return S4R_CFile_GetSize(this);
    return FX_SIZE(this);
}

/* 0x58A2D0: close */
int CFileEx::Close(const char *file, int line)
{
    if (FX_ARCHIVE(this)) {
        /* the archive flag and handle stay set */
        if (FX_MAPPED(this)) {
            io::archive::S4R_CLibraryArchive_UnmapView(&io::archive::CLibraryArchive::Instance(), (uint8_t *)FX_VIEW(this));
            FX_VIEW(this)   = 0;
            FX_MAPPED(this) = 0;
        } else {
            io::archive::S4R_CLibraryArchive_CloseKey(&io::archive::CLibraryArchive::Instance(), FX_HANDLE(this));
        }
        return 0;
    }
    if (FX_MAPPED(this)) {
        UnmapViewOfFile((void *)FX_VIEW(this));
        CloseHandle((HANDLE)FX_MAPPING(this));
        FX_MAPPING(this) = 0;
        FX_VIEW(this)    = 0;
        FX_MAPPED(this)  = 0;
        return 0;
    }
    return S4R_CFile_Close(this, file, line);
}

int CC_THISCALL S4R_CFileEx_Close(void *base, const char *file, int line)
{
    const int result = FromVirtualBase(base)->CFileEx::Close(file, line);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x58A360: seek; in a mapped file 0 = done, 1 = error (traced) */
int CFileEx::Seek(long offset, int origin, const char *file, int line)
{
    if (FX_MAPPED(this)) {
        switch (origin) {
        case SEEK_SET:
            if (offset < 0) {
                S4R_FileTrace("Negative fseek offset (%ld) with mode SEEK_SET", file, line, offset);
                return 1;
            }
            if (offset >= FX_SIZE(this)) {
                S4R_FileTrace("fseek offset (%ld) lies beyond file, mode SEEK_SET", file, line, offset);
                return 1;
            }
            FX_POS(this) = offset;
            return 0;
        case SEEK_CUR: {
            /* quirk of the original kept: the position is stored before the test, also when it fails */
            int pos      = FX_POS(this) + offset;
            FX_POS(this) = pos;
            if (pos >= FX_SIZE(this)) {
                S4R_FileTrace("fseek offset (%ld) lies beyond file, mode SEEK_CUR", file, line, pos);
                return 1;
            }
            return 0;
        }
        case SEEK_END: {
            /* bug of the original kept: the end position is size + offset - 1, one byte too early;
             * it is stored before the tests as well */
            int pos      = offset + FX_SIZE(this) - 1;
            FX_POS(this) = pos;
            if (pos < 0) {
                S4R_FileTrace("Negative fseek offset (%ld) with mode SEEK_END", file, line, pos);
                return 1;
            }
            if (pos >= FX_SIZE(this)) {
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
    if (FX_ARCHIVE(this))
        return io::archive::S4R_CLibraryArchive_SeekKey(&io::archive::CLibraryArchive::Instance(), FX_HANDLE(this), offset, origin);
    return S4R_CFile_Seek(this, offset, origin, file, line);
}

int CC_THISCALL S4R_CFileEx_Seek(void *base, long offset, int origin, const char *file, int line)
{
    const int result = FromVirtualBase(base)->CFileEx::Seek(offset, origin, file, line);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x58A4D0: MapFile(name, file, line): map a file from disk read-only, or else from the archive */
bool CFileEx::MapFile(const char *name, const char *file, int line)
{
    FX_ARCHIVE(this) = 0;
    HANDLE h = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        int ah = io::archive::S4R_CLibraryArchive_OpenFile(&io::archive::CLibraryArchive::Instance(), name, 0);
        if (ah == -1) {
            S4R_FileTrace("CFile::MapFile can't open file `%s'", file, line, name);
            ThrowFileException(io::FileExceptionCause::NotFound, name);
        }
        FX_SIZE(this) = io::archive::S4R_CLibraryArchive_SizeKey(&io::archive::CLibraryArchive::Instance(), ah);
        FX_VIEW(this) = (int)(uintptr_t)io::archive::S4R_CLibraryArchive_MapKey(&io::archive::CLibraryArchive::Instance(), ah);
        io::archive::S4R_CLibraryArchive_CloseKey(&io::archive::CLibraryArchive::Instance(), ah);
        FX_ARCHIVE(this) = 1;
        FX_MAPPED(this)  = 1;
        return true;
    }
    FX_SIZE(this)  = (int)GetFileSize(h, NULL);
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
    void *view     = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
    FX_VIEW(this)  = (int)(uintptr_t)view;
    if (!view) {
        crt_snprintf(msg, sizeof msg, "Unable map view of file. LastError was: %d", (int)GetLastError());
        S4R_FileTrace(msg, file, line);
        CloseHandle(mapping);
        CloseHandle(h);
        return false;
    }
    FX_MAPPING(this) = (int)(uintptr_t)mapping;
    FX_MAPPED(this)  = 1;
    CloseHandle(h);
    return true;
}

bool CC_THISCALL S4R_CFileEx_MapFile(void *base, const char *name, const char *file, int line)
{
    const bool result = FromVirtualBase(base)->CFileEx::MapFile(name, file, line);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x58A6A0: the mapped data */
uint8_t *CFileEx::GetData()
{
    return (uint8_t *)FX_VIEW(this);
}

uint8_t *CC_THISCALL S4R_CFileEx_GetData(void *base)
{
    uint8_t *const result = FromVirtualBase(base)->CFileEx::GetData();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x58A6B0: delete this (the scalar deleting destructor of the CFileEx, vtable slot 6) */
void CFileEx::Delete()
{
    delete this;
}

void CC_THISCALL S4R_CFileEx_Delete(void *base)
{
    FromVirtualBase(base)->CFileEx::Delete();
    S4R_NO_TAIL_JUMP();
}

/* ------------------------------------------------------------------------ */
/* the vtable slots 0 to 9 of the IFileEx subobject (0x5C1C68): thunks      */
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
    const long result = S4R_CFileEx_GetSize(FromVirtualBase(CFileEx_FromIFileEx(self)));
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

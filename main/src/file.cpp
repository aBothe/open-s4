/*
 * file.cpp - BaseLib's file classes CFile and CFileEx (..\BaseLib\Include\File.h, FileEx.h)
 *
 * CFile (0x30 bytes) wraps a C stdio FILE*: open with a mode bit set, read, write, seek, tell, size and
 * close (0x588EF0-0x589130). The FILE* comes from BaseLib's tracked fopen (0x59ED00) and is removed from
 * that list again on close (0x59F210 / 0x59F0F0); those stay original.
 *
 * CFileEx (0x54 bytes) = CFile + virtual base IFileEx. Its members (0x589F50-0x58A6B0) take `this` as
 * the IFileEx subobject at +0x50 and reach the CFile part at -0x50. A CFileEx reads a file from
 * disk through CFile, or, when fopen fails, from the game's archive (the file system at 0xA32D10),
 * and it can memory-map a file (MapFile) from disk or from the archive. The archive functions are
 * original.
 *
 * Errors are thrown as CBBFileException (BB_Support.dll) with the game's own _CxxThrowException, so
 * the original catch handlers see the same exceptions. The rebuilt frames have no C++ EH state: a
 * temporary that the original would destroy while unwinding is freed before the throw instead.
 */
#include "s4.h"

/* the MSVCRT FILE (its _flag at +0x0C) */
struct MsvcFile {
    char *ptr;
    int   cnt;
    char *base;
    int   flag;
};

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

/* ------------------------------------------------------------------------ */
/* original code that is still called                                       */
/* ------------------------------------------------------------------------ */

/* BaseLib's tracked fopen and its list of open files (debug bookkeeping) */
#define FUN_0059ed00_TrackedFopen  ((MsvcFile * (CC_CDECL *)(const char *, const char *, const char *, int))0x0059ED00)
#define FUN_0059f210_FindOpenFile  ((void *(CC_CDECL *)(MsvcFile *, const char *, const char *, int))0x0059F210)
#define FUN_0059f0f0_RemoveOpenFile ((void (CC_CDECL *)(void *))0x0059F0F0)

/* the game's archive file system (object at 0xA32D10): handle based */
#define g_archive                  ((void *)0x00A32D10)
#define FUN_0059e010_Archive_Open  ((int (CC_THISCALL *)(void *, const char *, int))0x0059E010)
#define FUN_0059e180_Archive_Read  ((int (CC_THISCALL *)(void *, int, void *, int))0x0059E180)
#define FUN_0059e510_Archive_Close ((void (CC_THISCALL *)(void *, int))0x0059E510)
#define FUN_0059e580_Archive_Seek  ((int (CC_THISCALL *)(void *, int, int, int))0x0059E580)
#define FUN_0059e600_Archive_Size  ((int (CC_THISCALL *)(void *, int))0x0059E600)
#define FUN_0059e6b0_Archive_Map   ((uint8_t * (CC_THISCALL *)(void *, int))0x0059E6B0)
#define FUN_0059e7f0_Archive_Unmap ((void (CC_THISCALL *)(void *, uint8_t *))0x0059E7F0)

/* CBBFileException(int code, const char *name), BB_Support.dll; thrown with the game's _CxxThrowException */
#define CBBFileException_ctor      ((void (CC_THISCALL *)(void *, int, const char *))IAT_PTR(0x005C1058))
#define game_CxxThrowException     ((void (CC_STDCALL *)(void *, const void *))0x005B0280)
#define TI_CBBFileException        ((const void *)0x0060D930)
#define CBBFILEEXCEPTION_SIZE      0x118

#define crt_fread    ((size_t (CC_CDECL *)(void *, size_t, size_t, MsvcFile *))IAT_PTR(0x005C16C4))
#define crt_fwrite   ((size_t (CC_CDECL *)(const void *, size_t, size_t, MsvcFile *))IAT_PTR(0x005C16C0))
#define crt_fseek    ((int (CC_CDECL *)(MsvcFile *, long, int))IAT_PTR(0x005C16B8))
#define crt_ftell    ((long (CC_CDECL *)(MsvcFile *))IAT_PTR(0x005C16BC))
#define crt_fclose   ((int (CC_CDECL *)(MsvcFile *))IAT_PTR(0x005C16C8))
#define crt_vsprintf ((int (CC_CDECL *)(char *, const char *, va_list))IAT_PTR(0x005C16B4))

static inline MsvcFile *&FileFp(CFile *f) { return *(MsvcFile **)&f->field2c; }

static void __attribute__((noinline)) ThrowFileException(int code, const char *name)
{
    alignas(8) uint8_t exc[CBBFILEEXCEPTION_SIZE];
    CBBFileException_ctor(exc, code, name);
    game_CxxThrowException(exc, TI_CBBFileException);
    /* not marked noreturn, so the callers keep their own ret N (tools/checkrets.py) */
}

/* ------------------------------------------------------------------------ */
/* CFile                                                                     */
/* ------------------------------------------------------------------------ */

/* 0x588970: the fopen mode text of a set of mode bits; 't' / 'b' set the text flag (+0x14).
 * The original appends to a std::string; the text is only passed on to fopen. */
static void ModeString(CFile *self, unsigned mode, char *out)
{
    out[0] = 0;
    if (mode & 0x20)
        strcat(out, "a");
    if (mode & 0x04)
        strcat(out, "r");
    if (mode & 0x08)
        strcat(out, "w");
    if (mode & 0x10)
        strcat(out, "+");
    if (mode & 0x01) {
        strcat(out, "t");
        self->field14 = 1;
    }
    if (mode & 0x02) {
        strcat(out, "b");
        self->field14 = 0;
    }
}

/* 0x588F20: CFile::Open(const char *name, int mode, const char *file, int line) */
void CC_THISCALL S4R_CFile_OpenC(CFile *self, const char *name, int mode, const char *file, int line)
{
    char modeText[8];
    ModeString(self, (unsigned)mode, modeText);
    MsvcFile *fp       = FUN_0059ed00_TrackedFopen(name, modeText, file, line);
    FileFp(self)   = fp;
    if (!fp)
        ThrowFileException(2, name);
}

/* 0x588EF0: CFile::Open(const std::string &name, int mode, const char *file, int line) */
void CC_THISCALL S4R_CFile_Open(CFile *self, const MsvcString *name, int mode, const char *file, int line)
{
    S4R_CFile_OpenC(self, name->CStr(), mode, file, line);
}

/* 0x589000: fread(buf, size, count) */
size_t CC_THISCALL S4R_CFile_Read(CFile *self, void *buf, size_t size, size_t count, const char *file, int line)
{
    return crt_fread(buf, size, count, FileFp(self));
}

/* 0x589020: fwrite(buf, size, count) */
size_t CC_THISCALL S4R_CFile_Write(CFile *self, const void *buf, size_t size, size_t count, const char *file, int line)
{
    return crt_fwrite(buf, size, count, FileFp(self));
}

/* 0x589040: fseek; for SEEK_CUR also an ftell whose result is not used */
int CC_THISCALL S4R_CFile_Seek(CFile *self, long offset, int origin, const char *file, int line)
{
    int r = crt_fseek(FileFp(self), offset, origin);
    if (origin == SEEK_CUR)
        crt_ftell(FileFp(self));
    return r;
}

/* 0x589080: ftell */
long CC_THISCALL S4R_CFile_Tell(CFile *self, const char *file, int line)
{
    return crt_ftell(FileFp(self));
}

/* 0x589090: the file size, by seeking to the end and back */
long CC_THISCALL S4R_CFile_GetSize(CFile *self)
{
    long pos = crt_ftell(FileFp(self));
    crt_fseek(FileFp(self), 0, SEEK_END);
    long size = crt_ftell(FileFp(self));
    crt_fseek(FileFp(self), pos, SEEK_SET);
    return size;
}

/* 0x5890D0: end of file (_IOEOF) */
int CC_THISCALL S4R_CFile_IsEof(CFile *self)
{
    return FileFp(self)->flag & 0x10;
}

/* 0x5890E0: close; removes the file from BaseLib's list of open files first */
int CC_THISCALL S4R_CFile_Close(CFile *self, const char *file, int line)
{
    MsvcFile *fp = FileFp(self);
    if (!fp)
        return 0;
    if (void *entry = FUN_0059f210_FindOpenFile(fp, "CFile::Close", file, line))
        FUN_0059f0f0_RemoveOpenFile(entry);
    int r        = crt_fclose(FileFp(self));
    FileFp(self) = NULL;
    return r;
}

/* 0x407280: the CFile constructor as used by CFileEx: name "test", delimiters " /\n\r\t" */
CFile *CC_THISCALL S4R_CFile_ctor(CFile *self)
{
    self->vptr = VTBL_IFile_base;
    self->name.InitEmpty();
    self->name.Assign("test");
    self->delimiters.InitEmpty();
    self->field2c = 0;
    self->vptr    = VTBL_CFile;
    self->field14 = 1;
    self->delimiters.Assign(" /\n\r\t");
    return self;
}

/* the members of CFile's destructor after the vptr store (0x403B40, 0x4073F0) */
static void CFile_Destroy(CFile *self)
{
    self->vptr = VTBL_CFile;
    S4R_CFile_Close(self, FILE_H, 0);
    self->delimiters.Free();
    self->name.Free();
    self->vptr = VTBL_IFile_base;
}

/* 0x403B40: CFile destructor */
void CC_THISCALL S4R_CFile_dtor(CFile *self)
{
    CFile_Destroy(self);
}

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
    MsvcFile *fp          = FUN_0059ed00_TrackedFopen(name, modeText, file, line);
    FileFp(&f->file)  = fp;
    if (fp)
        return;
    int h          = FUN_0059e010_Archive_Open(g_archive, name, 0);
    FX_HANDLE(f)   = h;
    if (h == -1)
        ThrowFileException(2, name);
    FX_ARCHIVE(f) = 1;
    FX_SIZE(f)    = FUN_0059e600_Archive_Size(g_archive, FX_HANDLE(f));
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
    int got = FUN_0059e180_Archive_Read(g_archive, FX_HANDLE(f), buf, bytes);
    if (got == -1)
        ThrowFileException(3, NULL);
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
            FUN_0059e7f0_Archive_Unmap(g_archive, (uint8_t *)FX_VIEW(f));
            FX_VIEW(f)   = 0;
            FX_MAPPED(f) = 0;
        } else {
            FUN_0059e510_Archive_Close(g_archive, FX_HANDLE(f));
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
        return FUN_0059e580_Archive_Seek(g_archive, FX_HANDLE(f), offset, origin);
    return S4R_CFile_Seek(&f->file, offset, origin, file, line);
}

/* 0x58A4D0: MapFile(name, file, line): map a file from disk read-only, or else from the archive */
bool CC_THISCALL S4R_CFileEx_MapFile(void *base, const char *name, const char *file, int line)
{
    CFileEx *f    = FX(base);
    FX_ARCHIVE(f) = 0;
    HANDLE h = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        int ah = FUN_0059e010_Archive_Open(g_archive, name, 0);
        if (ah == -1) {
            S4R_FileTrace("CFile::MapFile can't open file `%s'", file, line, name);
            ThrowFileException(2, name);
        }
        FX_SIZE(f) = FUN_0059e600_Archive_Size(g_archive, ah);
        FX_VIEW(f) = (int)(uintptr_t)FUN_0059e6b0_Archive_Map(g_archive, ah);
        FUN_0059e510_Archive_Close(g_archive, ah);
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

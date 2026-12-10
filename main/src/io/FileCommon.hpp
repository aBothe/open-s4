/* io/FileCommon.hpp - what io::CFile and io::CFileEx share: the C runtime's FILE, the tracked fopen, the archive, the
 * exception a failed file operation throws (private to CFile.cpp and CFileEx.cpp) */
#ifndef S4R_FILECOMMON_HPP
#define S4R_FILECOMMON_HPP

#include "s4.h"


/* the MSVCRT FILE (its _flag at +0x0C) */
namespace io {
struct MsvcFile {
    char *ptr;
    int   cnt;
    char *base;
    int   flag;
};
}

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

/* ------------------------------------------------------------------------ */
/* original code that is still called                                       */
/* ------------------------------------------------------------------------ */

/* BaseLib's tracked fopen and its list of open files (debug bookkeeping) */
#define FUN_0059ed00_TrackedFopen  ((io::MsvcFile * (CC_CDECL *)(const char *, const char *, const char *, int))0x0059ED00)
#define FUN_0059f210_FindOpenFile  ((void *(CC_CDECL *)(io::MsvcFile *, const char *, const char *, int))0x0059F210)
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

#define crt_fread    ((size_t (CC_CDECL *)(void *, size_t, size_t, io::MsvcFile *))IAT_PTR(0x005C16C4))
#define crt_fwrite   ((size_t (CC_CDECL *)(const void *, size_t, size_t, io::MsvcFile *))IAT_PTR(0x005C16C0))
#define crt_fseek    ((int (CC_CDECL *)(io::MsvcFile *, long, int))IAT_PTR(0x005C16B8))
#define crt_ftell    ((long (CC_CDECL *)(io::MsvcFile *))IAT_PTR(0x005C16BC))
#define crt_fclose   ((int (CC_CDECL *)(io::MsvcFile *))IAT_PTR(0x005C16C8))
#define crt_vsprintf ((int (CC_CDECL *)(char *, const char *, va_list))IAT_PTR(0x005C16B4))

static inline io::MsvcFile *&FileFp(io::CFile *f) { return *(io::MsvcFile **)&f->field2c; }

static inline void __attribute__((noinline)) ThrowFileException(int code, const char *name)
{
    alignas(8) uint8_t exc[CBBFILEEXCEPTION_SIZE];
    CBBFileException_ctor(exc, code, name);
    game_CxxThrowException(exc, TI_CBBFileException);
    /* not marked noreturn, so the callers keep their own ret N (tools/checkrets.py) */
}


/* CFile.cpp: shared with CFileEx.cpp */
void ModeString(io::CFile *self, unsigned mode, char *out); /* the fopen mode text of a BaseLib mode */
void CFile_Destroy(io::CFile *self);                         /* the members of io::CFile's destructor after the vptr store */

#endif

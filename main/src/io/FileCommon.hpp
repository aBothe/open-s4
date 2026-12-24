/* io/FileCommon.hpp - what io::CFile and io::CFileEx share: the C runtime's FILE, the tracked fopen, the archive, the
 * exception a failed file operation throws (private to CFile.cpp and CFileEx.cpp) */
#ifndef S4R_FILECOMMON_HPP
#define S4R_FILECOMMON_HPP

#include "s4.h"
#include "io/CFile.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"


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
#define TrackedFopen  ((io::MsvcFile * (CC_CDECL *)(const char *, const char *, const char *, int))0x0059ED00)
#define FindOpenFile  ((void *(CC_CDECL *)(io::MsvcFile *, const char *, const char *, int))0x0059F210)
#define RemoveOpenFile ((void (CC_CDECL *)(void *))0x0059F0F0)

/* the game's archive file system (object at 0xA32D10): handle based */

/* CBBFileException(int code, const char *name), BB_Support.dll; thrown with the game's _CxxThrowException */
#define CBBFileException_ctor      BBSupportFileExceptionConstruct
#define game_CxxThrowException     msvc6::CxxThrowException
#define TI_CBBFileException        ((const void *)0x0060D930)
#define CBBFILEEXCEPTION_SIZE      0x118


static inline io::MsvcFile *&FileFp(io::CFile *f) { return *(io::MsvcFile **)&f->field2c; }

static inline void __attribute__((noinline)) ThrowFileException(int code, const char *name)
{
    alignas(8) uint8_t exc[CBBFILEEXCEPTION_SIZE];
    if (code == 2) /* open failed; often caught by the caller, which then tries another file */
        S4R_Log("file could not be loaded: %s", name);
    CBBFileException_ctor(exc, code, name);
    game_CxxThrowException(exc, TI_CBBFileException);
    /* not marked noreturn, so the callers keep their own ret N (tools/checkrets.py) */
}


/* CFile.cpp: shared with CFileEx.cpp */
void ModeString(io::CFile *self, unsigned mode, char *out); /* the fopen mode text of a BaseLib mode */
void CFile_Destroy(io::CFile *self);                         /* the members of io::CFile's destructor after the vptr store */

#endif

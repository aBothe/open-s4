/* io/FileCommon.hpp - what io::CFile and io::CFileEx share: the C runtime's FILE, the tracked fopen, the archive, the
 * exception a failed file operation throws (private to CFile.cpp and CFileEx.cpp) */
#ifndef S4R_FILECOMMON_HPP
#define S4R_FILECOMMON_HPP

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "io/CFile.hpp"
#include "io/FileExceptionCause.hpp"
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

/* BaseLib's tracked fopen (0x59ED00, rebuilt in io/OpenFileList.cpp; its list of open files: io/OpenFileList.hpp) */
io::MsvcFile *TrackedFopen(const char *name, const char *mode, const char *srcFile, int32_t line);

/* the game's archive file system (object at 0xA32D10): handle based */

/* CBBFileException(int cause, const char *name), BB_Support.dll; thrown with the game's _CxxThrowException */
#define CBBFileException_ctor      BBSupportFileExceptionConstruct
#define game_CxxThrowException     msvc6::CxxThrowException
#define TI_CBBFileException        ((const void *)EXE_ADDRESS(0x0060D930))
#define CBBFILEEXCEPTION_SIZE      0x118


static inline io::MsvcFile *&FileFp(io::CFile *f) { return *(io::MsvcFile **)&f->msvcFile; }

static inline void __attribute__((noinline)) ThrowFileException(io::FileExceptionCause cause, const char *name)
{
    alignas(8) uint8_t exc[CBBFILEEXCEPTION_SIZE];
    if (cause == io::FileExceptionCause::NotFound) /* often caught by the caller, which then tries another file */
        S4R_Log("file could not be loaded: %s", name);
    CBBFileException_ctor(exc, static_cast<int>(cause), name);
    game_CxxThrowException(exc, TI_CBBFileException);
    /* not marked noreturn, so the callers keep their own ret N (tools/checkrets.py) */
}


/* CFile.cpp: shared with CFileEx.cpp */
void ModeString(io::CFile *self, unsigned mode, char *out); /* the fopen mode text of a BaseLib mode */
void CFile_Destroy(io::CFile *self);                         /* the members of io::CFile's destructor after the vptr store */

#endif

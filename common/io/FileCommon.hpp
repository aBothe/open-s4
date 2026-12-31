/* io/FileCommon.hpp - what io::CFile and io::CFileEx share: the C runtime's FILE, the tracked fopen, the archive, the
 * exception a failed file operation throws (private to CFile.cpp and CFileEx.cpp) */
#ifndef S4R_FILECOMMON_HPP
#define S4R_FILECOMMON_HPP

#include "io/ThrowFileException.hpp"
#include "io/CFile.hpp"
#include "io/FileExceptionCause.hpp"
#include "msvc6_crt.h"
#include "io/MsvcFile.hpp"



/* ------------------------------------------------------------------------ */
/* original code that is still called                                       */
/* ------------------------------------------------------------------------ */

/* BaseLib's tracked fopen (0x59ED00, rebuilt in io/OpenFileList.cpp; its list of open files: io/OpenFileList.hpp) */
io::MsvcFile *TrackedFopen(const char *name, const char *mode, const char *srcFile, int32_t line);

/* the game's archive file system (object at 0xA32D10): handle based */

static inline io::MsvcFile *&FileFp(io::CFile *f) { return *(io::MsvcFile **)&f->msvcFile; }

/* CFile.cpp: shared with CFileEx.cpp */
void ModeString(io::CFile *self, unsigned mode, char *out); /* the fopen mode text of a BaseLib mode */

#endif

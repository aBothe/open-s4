/* io/CFile.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CFILE_HPP
#define S4R_CFILE_HPP

#include "msvc6.h"

/* BaseLib CFile / CFileEx (classes from ..\BaseLib\Include\File.h and FileEx.h, inlined by the compiler).
 * They keep the original vtables; their out-of-line member functions are rebuilt in CFile.cpp. */
namespace io {
struct CFile {                  /* CFile : IFile, 0x30 bytes (RTTI ".?AVCFile@@") */
    const void *vptr;              /* +0x00 */
    MsvcString  name;              /* +0x04 */
    int         field14;           /* +0x14 */
    MsvcString  delimiters;        /* +0x18 */
    int         field28;           /* +0x28 */
    int         field2c;           /* +0x2c */
};
}
#define VTBL_IFile_base     ((const void *)0x005C1B48)
#define VTBL_CFile          ((const void *)0x005C1B68)
#define FILE_H              "..\\BaseLib\\Include\\File.h"
/* CFile.cpp: CFile (this = the CFile) */
void   CC_THISCALL S4R_CFile_Open(CFile *self, const MsvcString *name, int mode, const char *file, int line);
void   CC_THISCALL S4R_CFile_OpenC(CFile *self, const char *name, int mode, const char *file, int line);
size_t CC_THISCALL S4R_CFile_Read(CFile *self, void *buf, size_t size, size_t count, const char *file, int line);
size_t CC_THISCALL S4R_CFile_Write(CFile *self, const void *buf, size_t size, size_t count, const char *file, int line);
int    CC_THISCALL S4R_CFile_Seek(CFile *self, long offset, int origin, const char *file, int line);
long   CC_THISCALL S4R_CFile_Tell(CFile *self, const char *file, int line);
long   CC_THISCALL S4R_CFile_GetSize(CFile *self);
int    CC_THISCALL S4R_CFile_IsEof(CFile *self);
int    CC_THISCALL S4R_CFile_Close(CFile *self, const char *file, int line);
CFile *CC_THISCALL S4R_CFile_ctor(CFile *self); /* 0x407280: the CFile part of a CFileEx built with new */
void   CC_THISCALL S4R_CFile_dtor(CFile *self);
extern "C" void CC_CDECL S4R_FileTrace(const char *format, const char *file, int line, ...);
#define CBBFILEEXCEPTION_TYPE ".?AVCBBFileException@@" /* what BaseLib's file functions throw */

#endif

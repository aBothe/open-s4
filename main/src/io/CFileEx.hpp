/* io/CFileEx.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CFILEEX_HPP
#define S4R_CFILEEX_HPP

#include "msvc6.h"
#include "io/CFile.hpp"

/* BaseLib CFileEx (FileEx.h), see CFile.hpp */
namespace io {
struct CFileEx {                /* CFileEx : CFile, virtual IFileEx, 0x54 bytes */
    CFile    file;              /* +0x00 */
    const int  *vbptr;             /* +0x30 */
    int         field34;           /* +0x34 */
    uint8_t     flag38, flag39;    /* +0x38 */
    uint8_t     pad3a[2];
    int         field3c;           /* +0x3c */
    int         field40, field44, field48;
    int         vtordisp;          /* +0x4c */
    const void *vbaseVptr;         /* +0x50: the virtual base IFileEx */
};
}
#define VTBL_CFileEx        ((const void *)0x005C1C94)
#define VTBL_CFileEx_IFileEx ((const void *)0x005C1C68)
#define VTBL_IFileEx        ((const void *)0x005C1CB4)
#define VBTBL_CFileEx       ((const int *)0x005C1CDC)
#define FILEEX_H            "..\\BaseLib\\Include\\FileEx.h"
/* CFile.cpp: CFileEx (base = the IFileEx subobject at +0x50, as FileEx_Base gives it) */
void     CC_THISCALL S4R_CFileEx_Open(void *base, const MsvcString *name, int mode, bool map, const char *file, int line);
void     CC_THISCALL S4R_CFileEx_OpenC(void *base, const char *name, int mode, bool map, const char *file, int line);
int      CC_THISCALL S4R_CFileEx_Read(void *base, void *buf, int size, int count, const char *file, int line);
size_t   CC_THISCALL S4R_CFileEx_Write(void *base, const void *buf, size_t size, size_t count, const char *file, int line);
long     CC_THISCALL S4R_CFileEx_GetSize(CFileEx *f);
int      CC_THISCALL S4R_CFileEx_Close(void *base, const char *file, int line);
int      CC_THISCALL S4R_CFileEx_Seek(void *base, long offset, int origin, const char *file, int line);
bool     CC_THISCALL S4R_CFileEx_MapFile(void *base, const char *name, const char *file, int line);
uint8_t *CC_THISCALL S4R_CFileEx_GetData(void *base);
void     CC_THISCALL S4R_CFileEx_Delete(void *base);
void     CC_THISCALL S4R_CFileEx_dtor(CFileEx *f);
/* the inlined constructor and destructor of CFileEx (CStateMainMenu.cpp), and its virtual base IFileEx */
void  FileEx_Construct(CFileEx *f);
void  FileEx_Destruct(CFileEx *f);
void *FileEx_Base(CFileEx *f);

#endif

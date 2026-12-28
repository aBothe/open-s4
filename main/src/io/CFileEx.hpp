/* io/CFileEx.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CFILEEX_HPP
#define S4R_CFILEEX_HPP

#include "msvc6.h"
#include "io/CFile.hpp"
#include "WrapperTrace.hpp"

/* BaseLib io::CFileEx (FileEx.h), see CFile.hpp */
namespace io {
struct CFileEx {                /* io::CFileEx : io::CFile, virtual IFileEx, 0x54 bytes */
    io::CFile    file;              /* +0x00 */
    const int  *vbptr;             /* +0x30 */
    int         mapPosition;       /* +0x34: read position in a mapped file (FX_POS) */
    uint8_t     isFromArchive;     /* +0x38: opened from the game archive (FX_ARCHIVE) */
    uint8_t     isMapped;          /* +0x39: memory-mapped (FX_MAPPED) */
    uint8_t     pad3a[2];
    int         archiveHandle;     /* +0x3c: archive handle (FX_HANDLE) */
    int         fileSize;          /* +0x40: size of an archive or mapped file (FX_SIZE) */
    int         mappingHandle;     /* +0x44: file mapping handle (FX_MAPPING) */
    int         mappedView;        /* +0x48: mapped data (FX_VIEW) */
    int         vtordisp;          /* +0x4c */
    const void *vbaseVptr;         /* +0x50: the virtual base IFileEx */

    /* 0x589B20 (thiscall, four arguments: name, mode, map, most-derived flag; ret 0x10; returns this): the constructor with a name */
    CFileEx *Construct(const char *name, int mode, bool map, int32_t mostDerived);

    /* vtable slot 4 (GetSize; thiscall, no arguments): one body in the family, called directly */
    long CallGetSize();
};
}
#define VTBL_CFileEx        ((const void *)EXE_ADDRESS(0x005C1C94))
#define VTBL_CFileEx_IFileEx ((const void *)EXE_ADDRESS(0x005C1C68))
#define VTBL_IFileEx        ((const void *)EXE_ADDRESS(0x005C1CB4))
#define VBTBL_CFileEx       ((const int *)EXE_ADDRESS(0x005C1CDC))
#define FILEEX_H            "..\\BaseLib\\Include\\FileEx.h"
/* CFile.cpp: io::CFileEx (base = the IFileEx subobject at +0x50, as FileEx_Base gives it) */
io::CFileEx *CC_THISCALL S4R_CFileEx_Construct(io::CFileEx *self, const char *name, int mode, bool map, int32_t mostDerived); /* 0x589B20 */
void     CC_THISCALL S4R_CFileEx_Open(void *base, const msvc6::MsvcString *name, int mode, bool map, const char *file, int line);
void     CC_THISCALL S4R_CFileEx_OpenC(void *base, const char *name, int mode, bool map, const char *file, int line);
int      CC_THISCALL S4R_CFileEx_Read(void *base, void *buf, int size, int count, const char *file, int line);
size_t   CC_THISCALL S4R_CFileEx_Write(void *base, const void *buf, size_t size, size_t count, const char *file, int line);
long     CC_THISCALL S4R_CFileEx_GetSize(io::CFileEx *f);

inline long io::CFileEx::CallGetSize()
{
    S4R_COUNT_WRAPPER(CFileEx_GetSize);
    if (S4R_WRAPPER_VIRTUAL(CFileEx_GetSize))
        return reinterpret_cast<long (CC_THISCALL *)(void *)>(VFUNC(this, 4))(this);
    return S4R_CFileEx_GetSize(this);
}
int      CC_THISCALL S4R_CFileEx_Close(void *base, const char *file, int line);
int      CC_THISCALL S4R_CFileEx_Seek(void *base, long offset, int origin, const char *file, int line);
bool     CC_THISCALL S4R_CFileEx_MapFile(void *base, const char *name, const char *file, int line);
uint8_t *CC_THISCALL S4R_CFileEx_GetData(void *base);
void     CC_THISCALL S4R_CFileEx_Delete(void *base);
void     CC_THISCALL S4R_CFileEx_dtor(io::CFileEx *f);
/* 0x4074E0 (virtual slot 6 of VTBL_CFileEx; thiscall, one stack argument: the flags; ret 4; returns f): the scalar deleting
   destructor: the destructor body S4R_CFileEx_dtor, then game_delete when bit 0 of the flags is set */
io::CFileEx *CC_THISCALL S4R_CFileEx_ScalarDeleting(io::CFileEx *f, uint8_t flags);
/* the inlined constructor and destructor of io::CFileEx (CStateMainMenu.cpp), and its virtual base IFileEx */
void  FileEx_Construct(io::CFileEx *f);
void  FileEx_Destruct(io::CFileEx *f);
void *FileEx_Base(io::CFileEx *f);

/* Hook thunks of the ten vtable slots of VTBL_CFileEx_IFileEx (0x5C1C68; slot n at 0x4075C0 + 0x10 * n). Each one takes the
 * IFileEx subobject as this, runs the same displacement as the original ("sub ecx, [ecx-4]", and slot 7 also "sub ecx, 0x50")
 * and calls the rebuilt member with the same arguments. The thunk returns what the member returns. */
void     CC_THISCALL S4R_CFileEx_Slot0(void *self, const char *name, int mode, bool map, const char *file, int line); /* 0x4075C0 */
void     CC_THISCALL S4R_CFileEx_Slot1(void *self, const msvc6::MsvcString *name, int mode, bool map, const char *file, int line); /* 0x4075D0 */
bool     CC_THISCALL S4R_CFileEx_Slot2(void *self, const char *name, const char *file, int line); /* 0x4075E0 */
uint8_t *CC_THISCALL S4R_CFileEx_Slot3(void *self); /* 0x4075F0 */
int      CC_THISCALL S4R_CFileEx_Slot4(void *self, void *buf, int size, int count, const char *file, int line); /* 0x407600 */
size_t   CC_THISCALL S4R_CFileEx_Slot5(void *self, const void *buf, size_t size, size_t count, const char *file, int line); /* 0x407610 */
int      CC_THISCALL S4R_CFileEx_Slot6(void *self, long offset, int origin, const char *file, int line); /* 0x407620 */
long     CC_THISCALL S4R_CFileEx_Slot7(void *self); /* 0x407630 */
int      CC_THISCALL S4R_CFileEx_Slot8(void *self, const char *file, int line); /* 0x407640 */
void     CC_THISCALL S4R_CFileEx_Slot9(void *self); /* 0x407650 */

#endif

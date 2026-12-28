/* io/CFileEx_Construct.cpp - the constructor of io::CFileEx that takes a name (0x589B20) */
#include "io/CFileEx.hpp"
#include "io/CFile.hpp"
#include "UnwindGuard.hpp"

/* 0x589B20 (thiscall, four arguments: the name, the mode, the map flag, the most-derived flag; ret 0x10; returns this).
   Builds the io::CFile part (name "test", delimiters " /\n\r\t"), then the CFileEx part. Only the most-derived flag (the fourth
   argument, nonzero from every caller) stores the virtual base pointer and the virtual base vptr first. The original then reads
   the vbptr at +0x30 even when the flag is 0, so it reads the object's own field there: bug of the original kept. A nonzero mode
   opens the file on the IFileEx subobject; when the open throws, the io::CFile part is destroyed (CFile dtor, 0x403B40).
   The allocator bytes of the two strings take the low byte of the flag in the listing: the empty allocator, no value. */
io::CFileEx *io::CFileEx::Construct(const char *name, int mode, bool map, int32_t mostDerived)
{
    /* the source file name of the original's open (the string at 0x6667D0, not the FILEEX_H path of the other callers) */
    static const char *const kFileExSourceFile = "Include\\FileEx.h";
    static const int kFileExOpenLine           = 0x5C;

    if (mostDerived != 0) {
        vbptr     = VBTBL_CFileEx;
        vbaseVptr = VTBL_IFileEx;
    }
    file.vptr = VTBL_IFile_base;
    file.name.InitEmpty();
    file.name.Assign("test");
    file.delimiters.InitEmpty();
    file.msvcFile = 0;
    file.vptr    = VTBL_CFile;
    file.isTextMode = 1;
    file.delimiters.Assign(" /\n\r\t");

    /* the io::CFile part is destroyed when a later step throws (state 3 of the original's unwind map) */
    msvc6::UnwindGuard fileOnThrow([this] { S4R_CFile_dtor(&file); });

    file.vptr = VTBL_CFileEx;
    /* the virtual base IFileEx sits at +0x50 (the vbtable offset of +0x30 with entry 1 = 0x20): stored through the vbtable */
    const int virtualBaseOffset = vbptr[1];
    *(const void **)((char *)&vbptr + virtualBaseOffset)     = VTBL_CFileEx_IFileEx;
    *(int *)((char *)&vbptr + virtualBaseOffset - 4)         = virtualBaseOffset - 0x20; /* vtordisp */

    if (mode != 0) {
        mappingHandle = 0;
        mappedView    = 0;
        isFromArchive = 0;
        isMapped      = 0;
        file.msvcFile = 0;
        fileSize      = 0;
        mapPosition   = 0;
        S4R_CFileEx_OpenC(&vbaseVptr, name, mode, map, kFileExSourceFile, kFileExOpenLine);
    }

    fileOnThrow.Dismiss();
    return this;
}

/* 0x589B20 as a hook: the thiscall thunk of io::CFileEx::Construct */
io::CFileEx *CC_THISCALL S4R_CFileEx_Construct(io::CFileEx *self, const char *name, int mode, bool map, int32_t mostDerived)
{
    io::CFileEx *constructed = self->Construct(name, mode, map, mostDerived);
    S4R_NO_TAIL_JUMP();
    return constructed;
}

/* io/CFileEx_Construct.cpp - the constructors of io::CFileEx: the inlined constructor of the original, and the constructor
 * with a name (0x589B20) */
#include "io/CFileEx.hpp"
#include "io/CFile.hpp"

namespace io {

/* the inlined constructor of the original: the CFile part only; the mapping fields stay unwritten */
CFileEx::CFileEx()
{
    mappingHandle = 0;
    mappedView    = 0;
    isFromArchive = 0;
    isMapped      = 0;
    fileSize      = 0;
    mapPosition   = 0;
}

/* 0x589B20: the io::CFile part (name "test", delimiters " /\n\r\t") is built by its constructor, then the virtual base. A
 * nonzero mode opens the file on the IFileEx subobject, with the file kept as the original's open reports it. When the open
 * throws, the compiler destroys the CFile part. */
CFileEx::CFileEx(const char *name, int32_t mode, bool map)
{
    /* the source file name of the original's open (the string at 0x6667D0, not the FILEEX_H path of the other callers) */
    static const char *const kFileExSourceFile = "Include\\FileEx.h";
    static const int kFileExOpenLine           = 0x5C;

    if (mode != 0) {
        mappingHandle = 0;
        mappedView    = 0;
        isFromArchive = 0;
        isMapped      = 0;
        msvcFile      = 0;
        fileSize      = 0;
        mapPosition   = 0;
        OpenByName(name, mode, map, kFileExSourceFile, kFileExOpenLine);
    }
}

} /* namespace io */

/* 0x589B20 (thiscall, four arguments: the name, the mode, the map flag, the most-derived flag; ret 0x10; returns this). Every
 * caller passes a nonzero most-derived flag, the only case rebuilt (see io::CFileEx). */
io::CFileEx *CC_THISCALL S4R_CFileEx_Construct(io::CFileEx *self, const char *name, int mode, bool map, int32_t mostDerived)
{
    ::new (self) io::CFileEx(name, mode, map);
    S4R_NO_TAIL_JUMP();
    return self;
}

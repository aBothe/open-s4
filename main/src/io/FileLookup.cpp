/*
 * FileLookup.cpp - FindFile (0x4E0D30): where a file is, for the file checks of the installation
 */
#include "s4.h"
#include "io/FileLookup.hpp"
#include "io/CFileEx.hpp"
#include "io/FileCommon.hpp"
#include "io/archive/CLibraryArchive.hpp"

using io::CFileEx;
using msvc6::CatchTypeFrame;
using io::SFileLookup;

#define FUN_0059e8a0_ArchiveHasFile ((bool (CC_THISCALL *)(void *, const char *))0x0059E8A0)

namespace io {

/* the part that can throw: the file is opened and measured; a CBBFileException means it is not there */
static bool __attribute__((noinline)) OpenAndMeasure(CFileEx *f, const char *name, SFileLookup *out)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        S4R_CFileEx_OpenC(FileEx_Base(f), name, 6, false, FILEEX_H, 0x5C);
        out->size = (uint32_t)S4R_CFileEx_GetSize(f);
        if (f->flag38) {
            /* opened from disk: outside the library only */
            out->library = 0x100;
        } else {
            /* from the archive: inside the library, and outside it when the archive has it as well */
            bool archive = FUN_0059e8a0_ArchiveHasFile(&io::archive::CLibraryArchive::Instance(), name);
            out->library = 1 | (archive ? 0x100u : 0u);
        }
        CatchType_End(frame);
        return true;
    }
    return false;
}

/* 0x4e0d30 */
bool CC_CDECL S4R_FindFile(const char *name, SFileLookup *out)
{
    out->size    = 0;
    out->library = 0;
    if (!name || name[0] == 0)
        return false;

    CFileEx f;
    FileEx_Construct(&f);
    bool found = OpenAndMeasure(&f, name, out);
    S4R_CFileEx_Close(FileEx_Base(&f), FILEEX_H, 0x92);
    FileEx_Destruct(&f);
    return found;
}

}
/**
 * @file FileExists.cpp
 * @brief io (free function)
 * @details
 *   FileExists (0x4E3F60): whether the file is on disk or in the archive; CanOpenFile is the same check for other callers. Called by the add-on checks (CExtraCD.cpp). Checked: build and checkrets only.
 */

/*
 * FileExists.cpp - FileExists (0x4e3f60): whether a file can be opened through the game's file system (the archive
 * or the disk). Used by the add-on checks (CExtraCD.cpp).
 */
#include "msvc6.h"
#include "io/FileLookup.hpp"
#include "io/archive/CLibraryArchive.hpp"
#include "util/Log.hpp"

namespace io {

bool CanOpenFile(const char *name)
{
    DWORD attributes = GetFileAttributesA(name);
    if (attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY))
        return true;
    if (io::archive::CLibraryArchive::Instance().HasFile(name))
        return true;
    S4R_Log("file could not be loaded: %s", name);
    return false;
}

/* 0x4e3f60 (cdecl, one argument: the name; ret 0; returns al) - the original opens a CFileEx in read mode and catches
 * the CBBFileException of a missing file; the rebuild asks first and opens nothing */
bool CC_CDECL S4R_FileExists(const char *name)
{
    return CanOpenFile(name);
}

}

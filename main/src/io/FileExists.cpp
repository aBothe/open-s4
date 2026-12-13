/**
 * @file FileExists.cpp
 * @brief io (free function)
 * @details
 *   FileExists (0x4E3F60): builds a CFileEx, opens the file in read mode and destroys the object; a CBBFileException from the open means false. Called by the add-on checks (CExtraCD.cpp). Checked: build and checkrets only.
 */

/*
 * FileExists.cpp - FileExists (0x4e3f60): whether a file can be opened through the game's file system (CFileEx,
 * the archive or the disk). Used by the add-on checks (CExtraCD.cpp).
 */
#include "s4.h"
#include "io/FileLookup.hpp"
#include "io/CFile.hpp"
#include "io/CFileEx.hpp"

using io::CFileEx;
using msvc6::CatchTypeFrame;

namespace io {

/* the open of the file in read mode (CFileEx::Open, mode 6, call site FileEx.h line 0x5C) and its Close (line 0x92),
 * both inside the try block (state 4 of the original's EH table, which has one catch: CBBFileException, handler 0x4E40B0).
 * A CBBFileException from the open means that the file cannot be opened. */
static bool __attribute__((noinline)) OpenFileEx(CFileEx *f, const char *name)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        S4R_CFileEx_OpenC(FileEx_Base(f), name, 6, false, FILEEX_H, 0x5C);
        S4R_CFileEx_Close(FileEx_Base(f), FILEEX_H, 0x92);
        CatchType_End(frame);
        return true;
    }
    return false;
}

/* 0x4e3f60 - the original builds the CFileEx (inlined constructor), opens the file (the try block above) and destroys
 * it (the inlined destructor, which closes the file once more: the same two Close calls as the original). The string
 * temporaries of the original are the constructor's own strings ("test" and the delimiters). */
bool CC_CDECL S4R_FileExists(const char *name)
{
    CFileEx f;
    FileEx_Construct(&f);
    bool ok = OpenFileEx(&f, name);
    FileEx_Destruct(&f);
    return ok;
}

}

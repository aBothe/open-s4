/* files/ThrowFileException.cpp - the editor's side of io/ThrowFileException.hpp: the exception object is built by
 * BB_Support.dll and thrown with S4Editor.exe's type table, so the editor's own catch handlers take it. */
#include <stdint.h>

#include "msvc6.h"
#include "io/ThrowFileException.hpp"
#include "util/Log.hpp"
#include "imports/BBSupportImports.hpp"

void ThrowFileException(io::FileExceptionCause cause, const char *name)
{

    if (cause == io::FileExceptionCause::NotFound)
        S4R_Log("file could not be loaded: %s", name);
    alignas(4) uint8_t exception[0x118]; /* sizeof(CBBFileException) */
    /* BB_Support!CBBFileException::CBBFileException and MSVCRT!_CxxThrowException (msvc6::CxxThrowException) */
    ::editor::imports::bbsupport::FileExceptionConstructor()(exception, static_cast<int32_t>(cause), name ? name : ""); /* BB_Support reads it */
    msvc6::CxxThrowException(exception, reinterpret_cast<const void *>(0x44C7D8)); /* 0x44C7D8: the exe's ThrowInfo of the type */
}

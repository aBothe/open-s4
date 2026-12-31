/* files/ThrowFileException.cpp - the editor's side of io/ThrowFileException.hpp: the exception object is built by
 * BB_Support.dll and thrown with S4Editor.exe's type table, so the editor's own catch handlers take it. */
#include <stdint.h>

#include "Original.hpp"
#include "io/ThrowFileException.hpp"
#include "util/Log.hpp"

void ThrowFileException(io::FileExceptionCause cause, const char *name)
{
    using Construct = void(__thiscall *)(void *, int32_t, const char *);
    using Throw     = void(__stdcall *)(void *, const void *);

    if (cause == io::FileExceptionCause::NotFound)
        S4R_Log("file could not be loaded: %s", name);
    alignas(4) uint8_t exception[0x118]; /* sizeof(CBBFileException) */
    /* the import slots of BB_Support!CBBFileException::CBBFileException and MSVCRT!_CxxThrowException */
    editor::OriginalGlobal<Construct>(0x445018)(exception, static_cast<int32_t>(cause), name ? name : ""); /* BB_Support reads it */
    editor::OriginalGlobal<Throw>(0x445294)(exception, reinterpret_cast<const void *>(0x44C7D8));
}

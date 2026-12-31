/* files/ThrowFileException.cpp - the editor's side of io/ThrowFileException.hpp: throws the same CBBFileException class the game
 * throws (main\src\io\ThrowFileException.cpp). The catch clauses of the editor name that class too, and the runtime matches
 * the decorated name, so no ThrowInfo of S4Editor.exe (0x44C7D8) is needed. The throw sites of the original (0x42D690,
 * 0x42D7E0, 0x42DB70, 0x4309A0) are inside functions hooked to the C++ of common\io, which throw through here. */
#include "io/ThrowFileException.hpp"

#include "thrown/CBBFileException.hpp"
#include "util/Log.hpp"

void ThrowFileException(io::FileExceptionCause cause, const char *name)
{
    if (cause == io::FileExceptionCause::NotFound)
        S4R_Log("file could not be loaded: %s", name);
    throw ::CBBFileException(cause, name);
}

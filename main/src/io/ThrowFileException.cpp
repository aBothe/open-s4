/* io/ThrowFileException.cpp - the game's side of io/ThrowFileException.hpp */
#include "io/ThrowFileException.hpp"
#include "thrown/CBBFileException.hpp"
#include "util/Log.hpp"

void __attribute__((noinline)) ThrowFileException(io::FileExceptionCause cause, const char *name)
{
    if (cause == io::FileExceptionCause::NotFound) /* often caught by the caller, which then tries another file */
        S4R_Log("file could not be loaded: %s", name);
    throw ::CBBFileException(cause, name);
}

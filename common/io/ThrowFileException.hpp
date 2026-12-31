/* io/ThrowFileException.hpp - a failed file operation throws a CBBFileException. Each program that uses common\ defines
 * the function: the game throws the class of thrown\CBBFileException.hpp, the map editor's DLL the one of BB_Support.dll,
 * which the editor's own handlers catch. */
#ifndef S4R_THROWFILEEXCEPTION_HPP
#define S4R_THROWFILEEXCEPTION_HPP

#include "io/FileExceptionCause.hpp"

/* does not return; not declared so, or the callers would lose their own ret N (tools/checkrets.py) */
void ThrowFileException(io::FileExceptionCause cause, const char *name);

#endif

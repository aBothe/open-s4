/* SCommandLine.hpp - the split command line of the start-up, see s4.h and startup.cpp
 *
 * startup.cpp splits GetCommandLineA() into the argument count and the argument vector (allocated with the game's heap).
 * The struct has no fields: each accessor is the global at its address. The class is new (no class in the original).
 */
#ifndef S4R_UTIL_SCOMMANDLINE_HPP
#define S4R_UTIL_SCOMMANDLINE_HPP

#include "msvc6.h"

namespace util {

struct SCommandLine {
    static unsigned &Argc() { return GAME_VAR(unsigned, EXE_ADDRESS(0x00A32690)); }     /* number of arguments */
    static char **&Argv() { return GAME_VAR(char **, EXE_ADDRESS(0x00A3267C)); }        /* the arguments, Argc() of them */
};

}

#endif

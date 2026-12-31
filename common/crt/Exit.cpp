/* crt/Exit.cpp - the exit list of the game.
 *
 * In MSVCRT.DLL the functions the game registered with _onexit ran at its exit(), before anything this program's own C
 * runtime had registered. Both runtimes are the UCRT now; the game's list stays its own so that the order stays. */
#include "crt/Msvcrt.hpp"

#include <stdlib.h>
#include <windows.h>

namespace crt {
namespace {

using ExitFunction = void(__cdecl *)(void);

SRWLOCK       g_lock = SRWLOCK_INIT;
ExitFunction *g_functions;
size_t        g_count;
size_t        g_capacity;

ExitFunction Take()
{
    AcquireSRWLockExclusive(&g_lock);
    const ExitFunction function = g_count != 0 ? g_functions[--g_count] : nullptr;
    ReleaseSRWLockExclusive(&g_lock);
    return function;
}

} /* namespace */

int __cdecl AtExit(ExitFunction function)
{
    AcquireSRWLockExclusive(&g_lock);
    if (g_count == g_capacity) {
        const size_t capacity = g_capacity != 0 ? g_capacity * 2 : 64;
        void *const  grown = realloc(g_functions, capacity * sizeof(ExitFunction));
        if (grown == nullptr) {
            ReleaseSRWLockExclusive(&g_lock);
            return -1;
        }
        g_functions = static_cast<ExitFunction *>(grown);
        g_capacity = capacity;
    }
    g_functions[g_count++] = function;
    ReleaseSRWLockExclusive(&g_lock);
    return 0;
}

void __cdecl Exit(int code)
{
    while (const ExitFunction function = Take()) /* one registered meanwhile runs next, as in msvcrt */
        function();
    exit(code);
}

} /* namespace crt */

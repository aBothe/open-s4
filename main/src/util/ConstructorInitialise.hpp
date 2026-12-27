/* util/ConstructorInitialise.hpp - the string initialisers that the game's constructors of static objects run.
 *
 * Several originals take their allocator byte from [esp+3] right after `push ecx`. That is the top byte of the incoming ecx,
 * the object address when the constructor is called as a member, or whatever the caller left in ecx for the static
 * initialisers. The port reads the same byte from ecx (TopByteOfRegister), so it does exactly what the original does.
 */
#ifndef S4R_UTIL_CONSTRUCTORINITIALISE_HPP
#define S4R_UTIL_CONSTRUCTORINITIALISE_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace util {

/* the byte the original reads as [esp+3] after `push ecx`: bits 24..31 of the incoming ecx */
inline uint8_t TopByteOfRegister(uintptr_t registerValue)
{
    return static_cast<uint8_t>(registerValue >> 24);
}

/* a narrow string as the constructors leave it: the allocator byte, and no buffer (ptr, len and res are zero) */
inline void InitString(msvc6::MsvcString &string, uint8_t allocator)
{
    string.allocator = allocator;
    string.ptr = nullptr;
    string.len = 0;
    string.res = 0;
}

/* a wide string, the same way */
inline void InitWideString(msvc6::MsvcWString &string, uint8_t allocator)
{
    string.allocator = allocator;
    string.ptr = nullptr;
    string.len = 0;
    string.res = 0;
}

} /* namespace util */

#endif

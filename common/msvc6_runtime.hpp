/* msvc6_runtime.hpp - the C runtime functions the game code uses, by name: the UCRT's, or crt/Msvcrt.hpp where MSVCRT.DLL
 * behaved differently. The address in a comment is the exe's thunk for it. Included from msvc6.h. */
#ifndef S4R_MSVC6_RUNTIME_HPP
#define S4R_MSVC6_RUNTIME_HPP

#include <stdlib.h>

#include "crt/Msvcrt.hpp"

/* the UCRT's _CxxThrowException, by its name: the compiler has its own declaration of it */
extern "C" void __stdcall S4R_CxxThrowException(void *object, const void *throwInfo) __asm__("__CxxThrowException@8");

namespace msvc6 {

/* std::string (msvc6_string.h, which includes this header first): the typedef is repeated there */
template <class C> struct BasicString;
typedef BasicString<char> MsvcString;

/* operator delete (0x5AFEF6, cdecl, the block) */
inline void OperatorDelete(void *block)
{
    free(block);
}

/* operator new (0x5B0242, cdecl, the byte count): the block */
inline void *OperatorNew(uint32_t bytes)
{
    return crt::OperatorNew(bytes);
}

/* operator new (0x5B0242) for code that keeps the block as an integer address */
inline uint32_t OperatorNewAddress(uint32_t bytes)
{
    return reinterpret_cast<uint32_t>(crt::OperatorNew(bytes));
}

/* atexit (0x5B0204 in the exe): registers a function, or a destructor address, to run at exit */
inline int AtExit(void (CC_CDECL *function)(void))
{
    return crt::AtExit(function);
}

inline int AtExit(void *destructor)
{
    return crt::AtExit(reinterpret_cast<void (CC_CDECL *)(void)>(destructor));
}

/* _CxxThrowException (0x5B0280, stdcall, the exception object and its ThrowInfo): does not return */
inline void CxxThrowException(void *object, const void *throwInfo)
{
    S4R_CxxThrowException(object, throwInfo);
}

} /* namespace msvc6 */

#endif

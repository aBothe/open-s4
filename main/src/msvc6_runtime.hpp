/* msvc6_runtime.hpp - the C runtime and C++ runtime functions the game code uses, by name.
 *
 * Each function calls MSVCRT or MSVCP60 through the DLL's own import (msvc6_imports.h), so the same library code runs on
 * the same objects and heap as in the original. The address in a comment is the exe's thunk for it. Included from msvc6.h. */
#ifndef S4R_MSVC6_RUNTIME_HPP
#define S4R_MSVC6_RUNTIME_HPP

#include "msvc6_imports.h"

namespace msvc6 {

/* std::string (msvc6_string.h, which includes this header first): the typedef is repeated there */
template <class C> struct BasicString;
typedef BasicString<char> MsvcString;

/* operator delete (0x5AFEF6, cdecl, the block) */
inline void OperatorDelete(void *block)
{
    ((void (CC_CDECL *)(void *))s4r_slot_crt_free)(block);
}

/* operator new (0x5B0242, cdecl, the byte count): the block */
inline void *OperatorNew(uint32_t bytes)
{
    return ((void *(CC_CDECL *)(uint32_t))s4r_slot_crt_new)(bytes);
}

/* operator new (0x5B0242) for code that keeps the block as an integer address */
inline uint32_t OperatorNewAddress(uint32_t bytes)
{
    return ((uint32_t(CC_CDECL *)(uint32_t))s4r_slot_crt_new)(bytes);
}

/* atexit (0x5B0204 in the exe): registers a function, or a destructor address, to run at exit (MSVCRT's _onexit) */
inline int AtExit(void *destructor)
{
    return ((void *(CC_CDECL *)(void *))s4r_slot_crt_onexit)(destructor) ? 0 : -1;
}

inline int AtExit(void (CC_CDECL *function)(void))
{
    return AtExit(reinterpret_cast<void *>(function));
}

/* _CxxThrowException (0x5B0280, stdcall, the exception object and its ThrowInfo): does not return */
inline void CxxThrowException(void *object, const void *throwInfo)
{
    ((void(CC_STDCALL *)(void *, const void *))s4r_slot_crt_throw)(object, throwInfo);
}

/* __RTDynamicCast (0x5B03B0, cdecl): the object as the target type, or null */
inline void *RTDynamicCast(const void *object, long fromOffset, const void *fromType, const void *toType, int isReference)
{
    return ((void *(CC_CDECL *)(void *, long, const void *, const void *, int))s4r_slot_crt_dynamic_cast)(
        const_cast<void *>(object), fromOffset, fromType, toType, isReference);
}

/* std::operator+(const std::string &, const std::string &) (0x5B00C4, cdecl, the result buffer first) */
inline MsvcString *OperatorPlusString(MsvcString *result, const MsvcString *left, const MsvcString *right)
{
    return ((MsvcString * (CC_CDECL *)(MsvcString *, const MsvcString *, const MsvcString *))s4r_slot_cp_concat)(result, left, right);
}

/* std::operator+(const std::string &, const char *) (0x5B0118, cdecl, the result buffer first) */
inline MsvcString *OperatorPlusCStr(MsvcString *result, const MsvcString *left, const char *right)
{
    return ((MsvcString * (CC_CDECL *)(MsvcString *, const MsvcString *, const char *))s4r_slot_cp_concat_text)(result, left, right);
}

/* std::operator+(const char *, const std::string &) (0x5B013C, cdecl, the result buffer first) */
inline MsvcString *OperatorPlusCStrLeft(MsvcString *result, const char *left, const MsvcString *right)
{
    return ((MsvcString * (CC_CDECL *)(MsvcString *, const char *, const MsvcString *))s4r_slot_cp_concat_text_left)(result, left, right);
}

} /* namespace msvc6 */

#endif

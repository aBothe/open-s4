/* msvc6_runtime.hpp - the C runtime and C++ runtime functions of S4_Main.exe, by name.
 *
 * Each function calls the game's own entry at the address in its comment (a thunk into MSVCRT or MSVCP60 through the
 * game's IAT), so the same library code runs on the same objects as in the original. The calling convention is the one
 * of the original entry (its cast in the body). Included from msvc6.h. */
#ifndef S4R_MSVC6_RUNTIME_HPP
#define S4R_MSVC6_RUNTIME_HPP

namespace msvc6 {

/* std::string (msvc6_string.h, which includes this header first): the typedef is repeated there */
template <class C> struct BasicString;
typedef BasicString<char> MsvcString;

/* operator delete (0x5AFEF6, cdecl, the block) */
inline void OperatorDelete(void *block)
{
    ((void (CC_CDECL *)(void *))EXE_ADDRESS(0x005AFEF6))(block);
}

/* operator new (0x5B0242, cdecl, the byte count): the block */
inline void *OperatorNew(uint32_t bytes)
{
    return ((void *(CC_CDECL *)(uint32_t))EXE_ADDRESS(0x005B0242))(bytes);
}

/* operator new (0x5B0242) for code that keeps the block as an integer address */
inline uint32_t OperatorNewAddress(uint32_t bytes)
{
    return ((uint32_t(CC_CDECL *)(uint32_t))EXE_ADDRESS(0x005B0242))(bytes);
}

/* atexit (0x5B0204, cdecl): registers a function, or a destructor address, to run at exit */
inline int AtExit(void *destructor)
{
    return ((int (CC_CDECL *)(void *))EXE_ADDRESS(0x005B0204))(destructor);
}

inline int AtExit(void (CC_CDECL *function)(void))
{
    return ((int (CC_CDECL *)(void (CC_CDECL *)(void)))EXE_ADDRESS(0x005B0204))(function);
}

/* _CxxThrowException (0x5B0280, stdcall, the exception object and its ThrowInfo): does not return */
inline void CxxThrowException(void *object, const void *throwInfo)
{
    ((void(CC_STDCALL *)(void *, const void *))EXE_ADDRESS(0x005B0280))(object, throwInfo);
}

/* __RTDynamicCast (0x5B03B0, cdecl): the object as the target type, or null */
inline void *RTDynamicCast(const void *object, long fromOffset, const void *fromType, const void *toType, int isReference)
{
    return ((void *(CC_CDECL *)(void *, long, const void *, const void *, int))EXE_ADDRESS(0x005B03B0))(
        const_cast<void *>(object), fromOffset, fromType, toType, isReference);
}

/* std::operator+(const std::string &, const std::string &) (0x5B00C4, cdecl, the result buffer first) */
inline MsvcString *OperatorPlusString(MsvcString *result, const MsvcString *left, const MsvcString *right)
{
    return ((MsvcString * (CC_CDECL *)(MsvcString *, const MsvcString *, const MsvcString *))EXE_ADDRESS(0x005B00C4))(result, left, right);
}

/* std::operator+(const std::string &, const char *) (0x5B0118, cdecl, the result buffer first) */
inline MsvcString *OperatorPlusCStr(MsvcString *result, const MsvcString *left, const char *right)
{
    return ((MsvcString * (CC_CDECL *)(MsvcString *, const MsvcString *, const char *))EXE_ADDRESS(0x005B0118))(result, left, right);
}

/* std::operator+(const char *, const std::string &) (0x5B013C, cdecl, the result buffer first) */
inline MsvcString *OperatorPlusCStrLeft(MsvcString *result, const char *left, const MsvcString *right)
{
    return ((MsvcString * (CC_CDECL *)(MsvcString *, const char *, const MsvcString *))EXE_ADDRESS(0x005B013C))(result, left, right);
}

} /* namespace msvc6 */

#endif

/* msvc6_string.h - std::basic_string<C> as MSVCP60.DLL lays it out (VC6), for char and wchar_t
 *
 * A string is 16 bytes: the allocator object (1 byte, padded to 4), the buffer pointer, the length and the capacity
 * (_Myres). The buffer is managed by MSVCP60.DLL, called through S4_Main's import address table (IAT_PTR), so the same
 * library code runs on the same objects as in the original. The reference count of a buffer is the byte before it.
 *
 * Kept trivially copyable on purpose: the original passes strings by value (the callee destroys them), and a trivial
 * struct is passed exactly like VC6 passes the object. Construction and destruction are explicit (Init / InitEmpty /
 * Free). The rebuild is compiled without the standard library (-nostdinc++), so std::string is not used.
 *
 *   MsvcString  = BasicString<char>     (std::string)
 *   MsvcWString = BasicString<wchar_t>  (std::wstring, std::basic_string<unsigned short>)
 */
#ifndef S4R_MSVC6_STRING_H
#define S4R_MSVC6_STRING_H

#include "msvc6.h"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"

namespace msvc6 {

template <class C> struct BasicString;
typedef BasicString<char>    MsvcString;
typedef BasicString<wchar_t> MsvcWString;

/* ---- MSVCP60 imports of std::string (char) ---- */
#define MSVCP60_Tidy        msvcp_string_tidy
#define MSVCP60_Assign      msvcp_string_assign
#define MSVCP60_AssignStr   msvcp_string_assign_substr
#define MSVCP60_Grow        msvcp_string_grow   /* _Grow(n, keep) */
#define MSVCP60_EqCStr      msvcp_string_equals_cstr
#define MSVCP60_NeCStr      msvcp_string_differs_cstr
#define MSVCP60_NeStr       msvcp_string_differs
#define MSVCP60_EqStr       msvcp_string_equals
#define MSVCP60_CompareCStr msvcp_string_compare
#define MSVCP60_CopyCtor    msvcp_string_copy_ctor
#define MSVCP60_CtorAlloc   msvcp_string_ctor
#define MSVCP60_npos        (*msvcp_string_npos)

/* ---- MSVCP60 imports of std::wstring (wchar_t) ---- */
#define MSVCP60_WTidy       msvcp_wstring_tidy
#define MSVCP60_WAssign     msvcp_wstring_assign
#define MSVCP60_WAssignStr  msvcp_wstring_assign_substr
#define MSVCP60_WGrow       msvcp_wstring_grow  /* _Grow(n, keep) */
#define MSVCP60_WErase      msvcp_wstring_erase
#define MSVCP60_Wnpos       (*msvcp_wstring_npos)
#define MsvcWString_Nullstr msvcp_wstring_nullstr
/* "" used when a std::string has no buffer: the accessor below owns the import slot 0x5C1478 */
#define MsvcString_Nullstr  (msvc6::StringOps<char>::Nullstr())
#define MSVCRT_wcslen      crt_wcslen

/* ---- operator+ of the standard library, instantiated in S4_Main (thunks; the result is returned through the first
 *      argument, cdecl) ---- */
/* std::operator+(const std::string &, const char *) */
#define MSVCP60_Concat     msvc6::OperatorPlusCStr
/* std::operator+(const wchar_t *, const std::wstring &) */
#define MSVCP60_WConcat    msvcp_wstring_concat_cstr

/* the operations that differ between char and wchar_t */
template <class C> struct StringOps;

template <class C> struct BasicString {
    uint8_t allocator; /* +0x00: the allocator object (padded to 4 bytes), not read by the rebuilt code */
    uint8_t pad1[3];
    C      *ptr;       /* +0x04 */
    unsigned len;      /* +0x08 */
    unsigned res;      /* +0x0C */

    /* std::basic_string<C> s;   (_Tidy(false)) */
    void InitEmpty() { allocator = 0; StringOps<C>::Tidy(this, false); }
    /* std::basic_string<C> s(text); */
    void Init(const C *text) { InitEmpty(); Assign(text); }
    /* ~basic_string()   (_Tidy(true)) */
    void Free() { StringOps<C>::Tidy(this, true); }
    /* assign(text, n) */
    void Assign(const C *text, unsigned n) { StringOps<C>::Assign(this, text, n); }
    /* assign(text) */
    void Assign(const C *text) { Assign(text, StringOps<C>::Length(text)); }
    /* assign(other, 0, npos) */
    void Assign(const BasicString &other) { StringOps<C>::AssignStr(this, &other, 0, StringOps<C>::Npos()); }
    /* c_str(): "" when there is no buffer */
    const C *CStr() const { return ptr ? ptr : StringOps<C>::Nullstr(); }
    /* The release inlined in S4_Main (0x4961E0 and 0x496040, thiscall, plain ret). The buffer's reference count is the byte
     * before it: a count of 0 or 0xFF frees the buffer (operator delete at 0x5AFEF6, cdecl), anything else is decremented.
     * The block starts one element before the buffer (ptr - 1 byte for std::string, ptr - 2 bytes for std::wstring).
     * Then ptr, len and res are cleared. */
    void ReleaseShared() {
        if (ptr) {
            uint8_t *count = (uint8_t *)ptr - 1;
            if (*count != 0 && *count != 0xFF)
                --*count;
            else
                msvc6::OperatorDelete(ptr - 1);
        }
        ptr = 0;
        len = 0;
        res = 0;
    }
};

static_assert(sizeof(BasicString<char>) == 0x10, "std::string is 16 bytes");
static_assert(sizeof(BasicString<wchar_t>) == 0x10, "std::wstring is 16 bytes");
static_assert(offsetof(BasicString<char>, ptr) == 0x04, "std::string::ptr");
static_assert(offsetof(BasicString<wchar_t>, ptr) == 0x04, "std::wstring::ptr");

template <> struct StringOps<char> {
    static void         Tidy(MsvcString *s, bool keep) { MSVCP60_Tidy(s, keep); }
    static void         Assign(MsvcString *s, const char *text, unsigned n) { MSVCP60_Assign(s, text, n); }
    static void         AssignStr(MsvcString *s, const MsvcString *o, unsigned off, unsigned n) { MSVCP60_AssignStr(s, o, off, n); }
    static unsigned     Npos() { return MSVCP60_npos; }
    /* the import slot 0x5C1478 holds the "" that a std::string with no buffer points at */
    static const char  *Nullstr() { return msvcp_string_nullstr; }
    static unsigned     Length(const char *text) { return (unsigned)strlen(text); }
};

template <> struct StringOps<wchar_t> {
    static void            Tidy(MsvcWString *s, bool keep) { MSVCP60_WTidy(s, keep); }
    static void            Assign(MsvcWString *s, const wchar_t *text, unsigned n) { MSVCP60_WAssign(s, text, n); }
    static void            AssignStr(MsvcWString *s, const MsvcWString *o, unsigned off, unsigned n) { MSVCP60_WAssignStr(s, o, off, n); }
    static unsigned        Npos() { return MSVCP60_Wnpos; }
    static const wchar_t  *Nullstr() { return MsvcWString_Nullstr; }
    static unsigned        Length(const wchar_t *text) { return (unsigned)MSVCRT_wcslen(text); }
};

/* The dynamic initializer of a global std::string built from a literal (0x532600, 0x53EDC0). The listing zeroes the object (its
 * allocator byte is the top byte of the saved ecx: it has no value, the allocator is empty), calls _Tidy(true), and stops for an empty text.
 * Otherwise it calls _Copy(n), copies the bytes, sets len = n and the terminator. The listing's _Xlen check cannot fail for a
 * literal, so it is not reproduced. */
inline void InitMsvcStringFromLiteral(MsvcString &object, const char *text)
{
    object.allocator = 0;
    object.ptr = 0;
    object.len = 0;
    object.res = 0;
    unsigned n = StringOps<char>::Length(text);
    MSVCP60_Tidy(&object, true);
    if (n == 0)
        return;
    msvcp_string_copy_buffer(&object, n);
    __builtin_memcpy(object.ptr, text, n);
    object.len = n;
    object.ptr[n] = 0;
}

}

/* hook thunk for the two copies of BasicString<char>::ReleaseShared (0x4961E0, 0x496040); defined in msvc6_string.cpp */
void CC_THISCALL S4R_MsvcString_ReleaseShared(msvc6::MsvcString *self);
/* hook thunk for the std::string clear and release at 0x4E9C00 (thiscall, ret 0); defined in msvc6_string_clear.cpp */
void CC_THISCALL S4R_MsvcString_ClearAndRelease(msvc6::MsvcString *self);

#endif

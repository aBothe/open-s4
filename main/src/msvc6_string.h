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

namespace msvc6 {

template <class C> struct BasicString;
typedef BasicString<char>    MsvcString;
typedef BasicString<wchar_t> MsvcWString;

/* ---- MSVCP60 imports of std::string (char) ---- */
#define MSVCP60_Tidy        ((void (CC_THISCALL *)(msvc6::MsvcString *, bool))IAT_PTR(0x005C153C))
#define MSVCP60_Assign      ((msvc6::MsvcString * (CC_THISCALL *)(msvc6::MsvcString *, const char *, unsigned))IAT_PTR(0x005C156C))
#define MSVCP60_AssignStr   ((msvc6::MsvcString * (CC_THISCALL *)(msvc6::MsvcString *, const msvc6::MsvcString *, unsigned, unsigned))IAT_PTR(0x005C1594))
#define MSVCP60_Grow        ((bool (CC_THISCALL *)(msvc6::MsvcString *, unsigned, bool))IAT_PTR(0x005C154C))   /* _Grow(n, keep) */
#define MSVCP60_EqCStr      ((bool (CC_CDECL *)(const msvc6::MsvcString *, const char *))IAT_PTR(0x005C1430))
#define MSVCP60_NeCStr      ((bool (CC_CDECL *)(const msvc6::MsvcString *, const char *))IAT_PTR(0x005C1494))
#define MSVCP60_NeStr       ((bool (CC_CDECL *)(const msvc6::MsvcString *, const msvc6::MsvcString *))IAT_PTR(0x005C14B8))
#define MSVCP60_EqStr       ((bool (CC_CDECL *)(const msvc6::MsvcString *, const msvc6::MsvcString *))IAT_PTR(0x005C14C4))
#define MSVCP60_CompareCStr ((int (CC_THISCALL *)(const msvc6::MsvcString *, unsigned, unsigned, const char *, unsigned))IAT_PTR(0x005C142C))
#define MSVCP60_CopyCtor    ((msvc6::MsvcString * (CC_THISCALL *)(msvc6::MsvcString *, const msvc6::MsvcString *))IAT_PTR(0x005C13B0))
#define MSVCP60_CtorAlloc   ((msvc6::MsvcString * (CC_THISCALL *)(msvc6::MsvcString *, const void *))IAT_PTR(0x005C1568))
#define MSVCP60_npos        (*(const unsigned *)IAT_PTR(0x005C1558))
#define MsvcString_Nullstr  ((const char *)IAT_PTR(0x005C1478)) /* "" used when a std::string has no buffer */

/* ---- MSVCP60 imports of std::wstring (wchar_t) ---- */
#define MSVCP60_WTidy       ((void (CC_THISCALL *)(msvc6::MsvcWString *, bool))IAT_PTR(0x005C14DC))
#define MSVCP60_WAssign     ((msvc6::MsvcWString * (CC_THISCALL *)(msvc6::MsvcWString *, const wchar_t *, unsigned))IAT_PTR(0x005C14A0))
#define MSVCP60_WAssignStr  ((msvc6::MsvcWString * (CC_THISCALL *)(msvc6::MsvcWString *, const msvc6::MsvcWString *, unsigned, unsigned))IAT_PTR(0x005C150C))
#define MSVCP60_WGrow       ((bool (CC_THISCALL *)(msvc6::MsvcWString *, unsigned, bool))IAT_PTR(0x005C1414))  /* _Grow(n, keep) */
#define MSVCP60_WErase      ((msvc6::MsvcWString * (CC_THISCALL *)(msvc6::MsvcWString *, unsigned, unsigned))IAT_PTR(0x005C14C8))
#define MSVCP60_Wnpos       (*(const unsigned *)IAT_PTR(0x005C1508))
#define MsvcWString_Nullstr ((const wchar_t *)IAT_PTR(0x005C14D8))
#define MSVCRT_wcslen       ((size_t (CC_CDECL *)(const wchar_t *))IAT_PTR(0x005C1794))

/* ---- operator+ of the standard library, instantiated in S4_Main (thunks; the result is returned through the first
 *      argument, cdecl) ---- */
/* std::operator+(const std::string &, const char *) */
#define MSVCP60_Concat     ((msvc6::MsvcString * (CC_CDECL *)(msvc6::MsvcString *, const msvc6::MsvcString *, const char *))0x005B0118)
/* std::operator+(const wchar_t *, const std::wstring &) */
#define MSVCP60_WConcat    ((msvc6::MsvcWString * (CC_CDECL *)(msvc6::MsvcWString *, const wchar_t *, const msvc6::MsvcWString *))IAT_PTR(0x005C14BC))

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
     * Then ptr, len and res are cleared. */
    void ReleaseShared() {
        if (ptr) {
            uint8_t *count = (uint8_t *)ptr - 1;
            if (*count != 0 && *count != 0xFF)
                --*count;
            else
                ((void (CC_CDECL *)(void *))0x005AFEF6)(count);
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
    static const char  *Nullstr() { return MsvcString_Nullstr; }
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

}

/* hook thunk for the two copies of BasicString<char>::ReleaseShared (0x4961E0, 0x496040); defined in msvc6_string.cpp */
void CC_THISCALL S4R_MsvcString_ReleaseShared(msvc6::MsvcString *self);

#endif

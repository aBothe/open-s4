/* msvc6_string.h - std::basic_string<C> as MSVCP60.DLL lays it out and behaves (VC6), for char and wchar_t
 *
 * A string is 16 bytes: the allocator object (1 byte, padded to 4), the buffer pointer, the length and the capacity
 * (_Myres). The byte before the buffer is its reference count: copies share a buffer, 0xFF marks a frozen buffer that is
 * never shared. The block starts one element before the buffer (ptr - 1 for std::string, ptr - 2 bytes for std::wstring)
 * and is allocated with the operator new / delete of MSVCRT, which the stream classes of MSVCP60.DLL use as well, so
 * buffers pass between this code and the library.
 *
 * The members follow the listings of MSVCP60.DLL (version 6.0 next to the game); the address in a comment is the one in
 * that DLL. _Xlen and _Xran are still the library's (they throw std::length_error / std::out_of_range).
 *
 * Kept trivially copyable on purpose: the original passes strings by value (the callee destroys them), and a trivial
 * struct is passed exactly like VC6 passes the object. Construction and destruction are explicit (Init / InitEmpty /
 * InitCopy / Free). The rebuild is compiled without the standard library (-nostdinc++), so std::string is not used.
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

template <class C> struct BasicString {
    static constexpr unsigned npos = 0xFFFFFFFFu;
    static constexpr unsigned kMaxSize = sizeof(C) == 1 ? 0xFFFFFFFDu : 0x7FFFFFFDu;
    static constexpr uint8_t kFrozen = 0xFF;

    uint8_t allocator; /* +0x00: the allocator object (padded to 4 bytes), not read */
    uint8_t pad1[3];
    C      *ptr;       /* +0x04 */
    unsigned len;      /* +0x08 */
    unsigned res;      /* +0x0C */

    /* the "" of a string with no buffer (_Nullstr) */
    static const C *Nullstr();
    /* char_traits::length */
    static unsigned Length(const C *text);

    /* c_str(): "" when there is no buffer */
    const C *CStr() const { return ptr ? ptr : Nullstr(); }
    uint8_t &ReferenceCount() { return reinterpret_cast<uint8_t *>(ptr)[-1]; }

    /* ---- construction and destruction ---- */
    /* std::basic_string<C> s; */
    void InitEmpty() { allocator = 0; Tidy(false); }
    /* std::basic_string<C> s(text); */
    void Init(const C *text) { InitEmpty(); Assign(text); }
    /* std::basic_string<C> s(other); shares the buffer where it can */
    void InitCopy(const BasicString &other);
    /* std::basic_string<C> s(other, position, count, allocator); */
    void InitSubstring(const BasicString &other, unsigned position, unsigned count, uint8_t allocatorByte);
    /* ~basic_string() */
    void Free() { Tidy(true); }
    /* The release inlined in S4_Main (0x4961E0 and 0x496040, thiscall, plain ret): the same steps as _Tidy(true) */
    void ReleaseShared() { Tidy(true); }
    /* the default constructor and the destructor as the array iterators call them (thiscall, no argument) */
    static void CC_THISCALL ConstructElement(void *string);
    static void CC_THISCALL DestroyElement(void *string);

    /* ---- the buffer ---- */
    void Tidy(bool built);                   /* _Tidy: releases the buffer when built, then clears ptr, len and res */
    bool Grow(unsigned size, bool trim);     /* _Grow: an own buffer for size elements; false when there is nothing to write */
    void Copy(unsigned size);                /* _Copy: a new buffer of at least size elements with the old contents */
    void Split();                            /* _Split: a shared buffer is copied (up to its first 0) */
    void Freeze();                           /* _Freeze: an own buffer that later copies do not share */
    void Eos(unsigned size) { len = size; ptr[size] = 0; }

    /* ---- modifiers ---- */
    BasicString &Assign(const C *text, unsigned count);
    BasicString &Assign(const C *text) { return Assign(text, Length(text)); }
    BasicString &Assign(const BasicString &other, unsigned position, unsigned count);
    BasicString &Assign(const BasicString &other) { return Assign(other, 0, npos); }
    BasicString &Append(const C *text, unsigned count);
    BasicString &Append(const C *text) { return Append(text, Length(text)); }
    BasicString &Append(const BasicString &other, unsigned position, unsigned count);
    BasicString &Append(const BasicString &other) { return Append(other, 0, npos); }
    BasicString &AppendRepeated(unsigned count, C character); /* append(count, character) */
    BasicString &Erase(unsigned position, unsigned count);

    /* ---- queries ---- */
    unsigned Find(const C *text, unsigned position, unsigned count) const;
    /* compare(position, count, text, textLength) */
    int Compare(unsigned position, unsigned count, const C *text, unsigned textLength) const;
    int Compare(const BasicString &other) const { return Compare(0, len, other.CStr(), other.len); }
    /* substr(position, count), constructed into result (not yet a string) */
    BasicString *Substring(BasicString *result, unsigned position, unsigned count) const;

    /* std::operator+, constructed into result (not yet a string) */
    static BasicString *Concatenate(BasicString *result, const BasicString *left, const BasicString *right);
    static BasicString *Concatenate(BasicString *result, const BasicString *left, const C *right);
    static BasicString *Concatenate(BasicString *result, const C *left, const BasicString *right);
};

/* defined in msvc6_string.cpp */
template <> unsigned BasicString<char>::Length(const char *text);
template <> unsigned BasicString<wchar_t>::Length(const wchar_t *text);

typedef BasicString<char>    MsvcString;
typedef BasicString<wchar_t> MsvcWString;

static_assert(sizeof(BasicString<char>) == 0x10, "std::string is 16 bytes");
static_assert(sizeof(BasicString<wchar_t>) == 0x10, "std::wstring is 16 bytes");
static_assert(offsetof(BasicString<char>, ptr) == 0x04, "std::string::ptr");
static_assert(offsetof(BasicString<wchar_t>, ptr) == 0x04, "std::wstring::ptr");

/* std::operator==, != and < */
template <class C> inline bool operator==(const BasicString<C> &left, const BasicString<C> &right) { return left.Compare(right) == 0; }
template <class C> inline bool operator!=(const BasicString<C> &left, const BasicString<C> &right) { return left.Compare(right) != 0; }
template <class C> inline bool operator<(const BasicString<C> &left, const BasicString<C> &right) { return left.Compare(right) < 0; }
template <class C> inline bool operator==(const BasicString<C> &left, const C *right)
{
    return left.Compare(0, left.len, right, BasicString<C>::Length(right)) == 0;
}
template <class C> inline bool operator!=(const BasicString<C> &left, const C *right) { return !(left == right); }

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
    unsigned n = MsvcString::Length(text);
    object.Tidy(true);
    if (n == 0)
        return;
    object.Copy(n);
    __builtin_memcpy(object.ptr, text, n);
    object.Eos(n);
}

}

/* hook thunk for the two copies of BasicString<char>::ReleaseShared (0x4961E0, 0x496040); defined in msvc6_string.cpp */
void CC_THISCALL S4R_MsvcString_ReleaseShared(msvc6::MsvcString *self);
/* hook thunk for the std::string clear and release at 0x4E9C00 (thiscall, ret 0); defined in msvc6_string_clear.cpp */
void CC_THISCALL S4R_MsvcString_ClearAndRelease(msvc6::MsvcString *self);

#endif

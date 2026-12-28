/* io/stream/ReadEscapedChar.cpp - 0x40BC30 (cdecl: istream &, char *, bool; plain ret), the escaped character reader of the
 * text saves. The calls and their order are those of the listing: the MSVCP60 operator>>(istream &, char &) (0x5C15A4), the
 * MSVCRT isxdigit (0x5C1694) and toupper (0x5C1690), and the flags() of the istream's basic_ios (io/stream/BasicIos.hpp):
 * the skipws bit is cleared while the read runs when the flag is false, and the flags are restored with the format mask. */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_msvcp.h"
#include "io/stream/BasicIos.hpp"
#include "io/stream/ReadEscapedChar.hpp"

namespace {

/* MSVCP60 operator>>(istream &, char &) (cdecl; returns the stream) */
void *IstreamGetChar(void *stream, char *dest)
{
    return ((void *(CC_CDECL *)(void *, char *))IAT_PTR(EXE_ADDRESS(0x005C15A4)))(stream, dest);
}

/* MSVCRT isxdigit and toupper (cdecl, int) */
int CrtIsXDigit(int c)
{
    return ((int(CC_CDECL *)(int))IAT_PTR(EXE_ADDRESS(0x005C1694)))(c);
}

int CrtToUpper(int c)
{
    return ((int(CC_CDECL *)(int))IAT_PTR(EXE_ADDRESS(0x005C1690)))(c);
}

/* the value of an upper-case hex digit: '0'..'9' and 'A'..'F' (the listing subtracts 0x30 or 0x37) */
int HexValue(int upper)
{
    return upper <= '9' ? upper - '0' : upper - 'A' + 10;
}

/* the skipws flag (bit 0 of flags()) and the format mask the reader restores the flags with */
constexpr uint32_t kSkipws = 0x0001;
constexpr uint32_t kFmtMask = 0x7FFF;

}

namespace io {
namespace stream {

void ReadCharFrom(msvc6::IStream &stream, char *dest)
{
    IstreamGetChar(&stream, dest);
}

bool ReadEscapedChar(msvc6::IStream &stream, char *out, bool skipWhitespace)
{
    BasicIos &ios = BasicIos::Of(stream);
    const uint32_t savedFlags = ios.fmtFlags;
    if (!skipWhitespace)
        ios.fmtFlags = savedFlags & ~kSkipws;

    /* The original keeps this char in the slot of the skipWhitespace argument, so the slot starts with the flag's byte: a
     * read that fails leaves it so. */
    char c = static_cast<char>(skipWhitespace);
    ReadCharFrom(stream, &c);
    if (c != '\\') {
        *out = c;
        ios.fmtFlags = savedFlags & kFmtMask;
        return false;
    }

    /* an escape: the character after the backslash */
    ReadCharFrom(stream, &c);
    if (c == '\\') {
        *out = c;
        ios.fmtFlags = savedFlags & kFmtMask;
        return true;
    }

    /* the third character is read before the digit tests. The original keeps it in byte 2 of the ecx its prologue pushed,
     * so after a failed read it holds whatever the caller had there; C cannot reproduce that, any byte will do. */
    char low = static_cast<char>(reinterpret_cast<uintptr_t>(&stream));
    ReadCharFrom(stream, &low);
    if (CrtIsXDigit(c) && CrtIsXDigit(low)) {
        const int high = HexValue(CrtToUpper(c));
        const int lowValue = HexValue(CrtToUpper(low));
        *out = static_cast<char>((high << 4) | lowValue);
        ios.fmtFlags = savedFlags & kFmtMask;
        return true;
    }

    /* a broken escape: the flags are restored, failbit is set (badbit when there is no buffer), nothing is stored */
    ios.fmtFlags = savedFlags & kFmtMask;
    ios.SetFailure();
    return true;
}

}
}

/* 0x40BC30 as a hook thunk */
namespace io {
namespace stream {

bool CC_CDECL S4R_ReadEscapedChar(msvc6::IStream *stream, char *out, bool skipWhitespace)
{
    const bool escaped = ReadEscapedChar(*stream, out, skipWhitespace);
    S4R_NO_TAIL_JUMP();
    return escaped;
}

}
}

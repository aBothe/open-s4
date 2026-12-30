/* io/stream/ReadEscapedChar.cpp - 0x40BC30 (cdecl: istream &, char *, bool; plain ret), the escaped character reader of the
 * text saves. The calls and their order are those of the listing: the character reads, the MSVCRT isxdigit (0x5C1694) and
 * toupper (0x5C1690), and the reader's blank skipping, which is off while the read runs when the flag is false. */
#include "s4.h"
#include "msvc6.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/ReadEscapedChar.hpp"

namespace {

/* MSVCRT isxdigit and toupper (cdecl, int) */
int CrtIsXDigit(int c)
{
    return ((int(CC_CDECL *)(int))s4r_slot_crt_isxdigit)(c);
}

int CrtToUpper(int c)
{
    return ((int(CC_CDECL *)(int))s4r_slot_crt_toupper)(c);
}

/* the value of an upper-case hex digit: '0'..'9' and 'A'..'F' (the listing subtracts 0x30 or 0x37) */
int HexValue(int upper)
{
    return upper <= '9' ? upper - '0' : upper - 'A' + 10;
}

}

namespace io {
namespace stream {

void ReadCharFrom(io::stream::TextReader &stream, char *dest)
{
    stream.ReadCharacter(*dest);
}

bool ReadEscapedChar(io::stream::TextReader &stream, char *out, bool skipWhitespace)
{
    /* a read that throws leaves the skipping off: the reader has failed then, and no later read gets to it */
    const bool savedSkipBlanks = stream.SkipsBlanks();
    if (!skipWhitespace)
        stream.SetSkipBlanks(false);

    /* The original keeps this char in the slot of the skipWhitespace argument, so the slot starts with the flag's byte: a
     * read that fails leaves it so. */
    char c = static_cast<char>(skipWhitespace);
    ReadCharFrom(stream, &c);
    if (c != '\\') {
        *out = c;
        stream.SetSkipBlanks(savedSkipBlanks);
        return false;
    }

    /* an escape: the character after the backslash */
    ReadCharFrom(stream, &c);
    if (c == '\\') {
        *out = c;
        stream.SetSkipBlanks(savedSkipBlanks);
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
        stream.SetSkipBlanks(savedSkipBlanks);
        return true;
    }

    /* a broken escape: the skipping is restored, the reader fails, nothing is stored */
    stream.SetSkipBlanks(savedSkipBlanks);
    stream.SetFailed();
    return true;
}

}
}

/* 0x40BC30 as a hook thunk */
namespace io {
namespace stream {

bool CC_CDECL S4R_ReadEscapedChar(io::stream::TextReader *stream, char *out, bool skipWhitespace)
{
    const bool escaped = ReadEscapedChar(*stream, out, skipWhitespace);
    S4R_NO_TAIL_JUMP();
    return escaped;
}

}
}

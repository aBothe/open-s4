/* util/DumpEscapedChar.cpp - the debug dump's char writer (0x40BAA0), see DumpEscapedChar.hpp */
#include "util/DumpEscapedChar.hpp"

namespace util {

namespace {

/* the format flags (ios_base::_Fmtfl) of a stream: the dword at the ios part of the stream, found through the vbase offset in the
   vbtable that the stream's first dword points to (the original's mov eax,[esi]; mov ecx,[eax+4]; [ecx+esi+0xC]) */
uint32_t &FormatFlags(msvc6::OStream &os)
{
    uint8_t *const stream = reinterpret_cast<uint8_t *>(&os);
    const uint8_t *const vbtable = *reinterpret_cast<const uint8_t *const *>(stream);
    const int32_t vbase = *reinterpret_cast<const int32_t *>(vbtable + 4);
    return *reinterpret_cast<uint32_t *>(stream + vbase + 0xC);
}

/* the MSVCRT isprint (0x5C1740, cdecl, the char as an int, sign-extended like the original's movsx) */
bool IsPrint(char c)
{
    return ((int(CC_CDECL *)(int))IAT_PTR(0x005C1740))(static_cast<int>(c)) != 0;
}

}

void *DumpEscapedChar(msvc6::OStream &os, char c, char delim)
{
    /* a backslash: two backslashes (the second write goes to the stream the first one returned) */
    if (c == '\\') {
        msvc6::OStream &first = os << '\\';
        msvc6::OStream &second = first << '\\';
        return &second;
    }

    if (IsPrint(c) && c != delim) {
        msvc6::OStream &written = os << c;
        return &written;
    }

    /* the escape: the flags are read before the backslash is written */
    const uint32_t savedFlags = FormatFlags(os);
    os << '\\';

    /* setf(hex, basefield): clears 0x200 (dec) and 0x400 (oct), sets 0x800 (hex) */
    uint32_t &flags = FormatFlags(os);
    flags = (flags & ~0x600u) | 0x800u;

    const int highNibble = (static_cast<uint8_t>(c) >> 4) & 0xF;
    const int lowNibble = static_cast<uint8_t>(c) & 0xF;
    msvc6::OStream &afterHigh = os << static_cast<short>(highNibble);
    afterHigh << static_cast<short>(lowNibble);

    /* the saved flags come back with bit 0x8000 cleared */
    FormatFlags(os) = savedFlags & 0x7FFFu;

    /* the original's eax here is the vtable pointer of the stream (mov eax,[esi] after the last write) */
    return *reinterpret_cast<void *const *>(&os);
}

}

void *CC_CDECL S4R_DumpEscapedChar(msvc6::OStream *stream, int c, int delim)
{
    void *const eax = util::DumpEscapedChar(*stream, static_cast<char>(c), static_cast<char>(delim));
    S4R_NO_TAIL_JUMP();
    return eax;
}

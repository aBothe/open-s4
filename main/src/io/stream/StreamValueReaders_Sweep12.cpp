/* io/stream/StreamValueReaders_Sweep12.cpp - the scalar readers of 0x408A50 .. 0x408E20 (sweep 12). Calling convention of each
 * original: cdecl, one stack argument (the stream), the return width as in the header. Every reader ends with the stream
 * state test of the listing: failbit or badbit (mask 6) throws (de)-serialisation error, object 0x5C1F8C, info 0x60C8F8. */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"
#include "io/stream/BasicIos.hpp"
#include "io/stream/ReadEscapedChar.hpp"
#include "io/stream/StreamValueReaders_Sweep12.hpp"

namespace {

/* the throw of the failed read: an object of its vtable alone (0x5C1F8C), thrown with the info 0x60C8F8 (as CLoadedObjectMap::ReadId) */
void ThrowStreamReadError()
{
    const void *exception = reinterpret_cast<const void *>(EXE_ADDRESS(0x005C1F8C));
    msvc6::CxxThrowException(&exception, reinterpret_cast<const void *>(EXE_ADDRESS(0x0060C8F8)));
}

/* the state test after a read: failbit (2) or badbit (4) of the stream's iostate */
void RequireGoodStream(msvc6::IStream &stream)
{
    if (io::stream::BasicIos::Of(stream).state & 6)
        ThrowStreamReadError();
}

/* MSVCP60 operator>>(istream &, double &) (0x5C1540, thiscall, one argument; returns the stream) */
void ReadDoubleFromImport(msvc6::IStream &stream, double *value)
{
    ((void *(CC_THISCALL *)(void *, double *))IAT_PTR(EXE_ADDRESS(0x005C1540)))(&stream, value);
}

}

namespace io {
namespace stream {

uint8_t ReadShortLowByte(msvc6::IStream &stream)
{
    int16_t value = 0;
    stream >> &value;
    RequireGoodStream(stream);
    return static_cast<uint8_t>(value);
}

uint16_t ReadUnsignedShort(msvc6::IStream &stream)
{
    uint16_t value = 0;
    stream >> &value;
    RequireGoodStream(stream);
    return value;
}

uint32_t ReadUnsignedInt(msvc6::IStream &stream)
{
    uint32_t value = 0;
    stream >> &value;
    RequireGoodStream(stream);
    return value;
}

int16_t ReadSignedShort(msvc6::IStream &stream)
{
    int16_t value = 0;
    stream >> &value;
    RequireGoodStream(stream);
    return value;
}

int32_t ReadSignedInt(msvc6::IStream &stream)
{
    int32_t value = 0;
    stream >> &value;
    RequireGoodStream(stream);
    return value;
}

double ReadDouble(msvc6::IStream &stream)
{
    double value = 0.0;
    ReadDoubleFromImport(stream, &value);
    RequireGoodStream(stream);
    return value;
}

double ReadTokenAsDouble(msvc6::IStream &stream)
{
    /* 256 bytes; the original zeroes the first 255 (rep stosd 63, stosw, stosb) and leaves the last one as it is */
    char buffer[256];
    __builtin_memset(buffer, 0, 255);

    /* blanks before the token: each read overwrites buffer[0] */
    do {
        stream.InRead(buffer, 1);
    } while (buffer[0] == ' ');

    /* the token up to and including the terminating space; the zeroed bytes after it end the text for atof */
    char *cursor = buffer + 1;
    bool isSpace = false;
    do {
        stream.InRead(cursor, 1);
        isSpace = *cursor == ' ';
        ++cursor;
    } while (!isSpace);

    /* atof runs before the state test, as in the listing */
    const double value = crt_atof(buffer);
    RequireGoodStream(stream);
    return value;
}

uint8_t ReadEscapedByte(msvc6::IStream &stream)
{
    /* the original's argument slot holds the stream pointer until the escape reader stores into it */
    char value = static_cast<char>(reinterpret_cast<uintptr_t>(&stream));
    ReadEscapedChar(stream, &value, true);
    RequireGoodStream(stream);
    return static_cast<uint8_t>(value);
}

uint8_t ReadBoolByte(msvc6::IStream &stream)
{
    /* operator>>(bool &) writes its byte into the argument slot, which holds the stream pointer's low byte before the read */
    uint8_t slot = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(&stream));
    stream >> reinterpret_cast<bool *>(&slot);
    RequireGoodStream(stream);
    return slot;
}

}
}

/* hook thunks: the original's cdecl entries, each calls its reader and keeps its own ret */
namespace io {
namespace stream {

uint8_t CC_CDECL S4R_ReadShortLowByte(msvc6::IStream *stream)
{
    const uint8_t value = ReadShortLowByte(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint8_t CC_CDECL S4R_ReadShortLowByteTwin(msvc6::IStream *stream)
{
    const uint8_t value = ReadShortLowByte(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint16_t CC_CDECL S4R_ReadUnsignedShort(msvc6::IStream *stream)
{
    const uint16_t value = ReadUnsignedShort(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint32_t CC_CDECL S4R_ReadUnsignedInt(msvc6::IStream *stream)
{
    const uint32_t value = ReadUnsignedInt(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

int16_t CC_CDECL S4R_ReadSignedShort(msvc6::IStream *stream)
{
    const int16_t value = ReadSignedShort(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

int32_t CC_CDECL S4R_ReadSignedInt(msvc6::IStream *stream)
{
    const int32_t value = ReadSignedInt(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

double CC_CDECL S4R_ReadDouble(msvc6::IStream *stream)
{
    const double value = ReadDouble(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

double CC_CDECL S4R_ReadTokenAsDouble(msvc6::IStream *stream)
{
    const double value = ReadTokenAsDouble(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint8_t CC_CDECL S4R_ReadEscapedByte(msvc6::IStream *stream)
{
    const uint8_t value = ReadEscapedByte(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint8_t CC_CDECL S4R_ReadBoolByte(msvc6::IStream *stream)
{
    const uint8_t value = ReadBoolByte(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

}
}

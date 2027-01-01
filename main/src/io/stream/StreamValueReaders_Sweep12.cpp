/* io/stream/StreamValueReaders_Sweep12.cpp - the scalar readers of 0x408A50 .. 0x408E20 (sweep 12). Calling convention of each
 * original: cdecl, one stack argument (the stream), the return width as in the header. Every reader ends with the stream
 * state test of the listing: failbit or badbit (mask 6) throws (de)-serialisation error, SerialError, info 0x60C8F8. */
#include "game/persistence/SerialError.hpp"
#include "msvc6.h"
#include "msvc6_crt.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/ReadEscapedChar.hpp"
#include "io/stream/StreamValueReaders_Sweep12.hpp"

namespace {

/* the throw of the failed read: the (de)-serialisation error (as CLoadedObjectMap::ReadId) */
void ThrowStreamReadError()
{
    game::persistence::SerialError::Throw();
}

/* the state test after a read */
void RequireGoodStream(io::stream::TextReader &stream)
{
    if (stream.Failed())
        ThrowStreamReadError();
}

}

namespace io {
namespace stream {

uint8_t ReadShortLowByte(io::stream::TextReader &stream)
{
    int16_t value = 0;
    stream >> &value;
    RequireGoodStream(stream);
    return static_cast<uint8_t>(value);
}

uint16_t ReadUnsignedShort(io::stream::TextReader &stream)
{
    uint16_t value = 0;
    stream >> &value;
    RequireGoodStream(stream);
    return value;
}

uint32_t ReadUnsignedInt(io::stream::TextReader &stream)
{
    uint32_t value = 0;
    stream >> &value;
    RequireGoodStream(stream);
    return value;
}

int16_t ReadSignedShort(io::stream::TextReader &stream)
{
    int16_t value = 0;
    stream >> &value;
    RequireGoodStream(stream);
    return value;
}

int32_t ReadSignedInt(io::stream::TextReader &stream)
{
    int32_t value = 0;
    stream >> &value;
    RequireGoodStream(stream);
    return value;
}

double ReadTokenAsDouble(io::stream::TextReader &stream)
{
    /* 256 bytes; the original zeroes the first 255 only. Bug of the original fixed: a token of 255 bytes or more is cut,
       so the last byte is zeroed as the terminator */
    char buffer[256];
    __builtin_memset(buffer, 0, sizeof buffer);

    /* blanks before the token: each read overwrites buffer[0] */
    do {
        stream.Read(buffer, 1);
    } while (buffer[0] == ' ');

    /* the token up to and including the terminating space; the zeroed bytes after it end the text for atof */
    char *cursor = buffer + 1;
    bool isSpace = false;
    do {
        stream.Read(cursor, 1);
        isSpace = *cursor == ' ';
        if (cursor < buffer + sizeof buffer - 2)
            ++cursor;
    } while (!isSpace);

    /* atof runs before the state test, as in the listing */
    const double value = crt_atof(buffer);
    RequireGoodStream(stream);
    return value;
}

uint8_t ReadEscapedByte(io::stream::TextReader &stream)
{
    /* the original's argument slot holds the stream pointer until the escape reader stores into it */
    char value = static_cast<char>(reinterpret_cast<uintptr_t>(&stream));
    ReadEscapedChar(stream, &value, true);
    RequireGoodStream(stream);
    return static_cast<uint8_t>(value);
}

uint8_t ReadBoolByte(io::stream::TextReader &stream)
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

uint8_t CC_CDECL S4R_ReadShortLowByte(io::stream::TextReader *stream)
{
    const uint8_t value = ReadShortLowByte(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint8_t CC_CDECL S4R_ReadShortLowByteTwin(io::stream::TextReader *stream)
{
    const uint8_t value = ReadShortLowByte(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint16_t CC_CDECL S4R_ReadUnsignedShort(io::stream::TextReader *stream)
{
    const uint16_t value = ReadUnsignedShort(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint32_t CC_CDECL S4R_ReadUnsignedInt(io::stream::TextReader *stream)
{
    const uint32_t value = ReadUnsignedInt(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

int16_t CC_CDECL S4R_ReadSignedShort(io::stream::TextReader *stream)
{
    const int16_t value = ReadSignedShort(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

int32_t CC_CDECL S4R_ReadSignedInt(io::stream::TextReader *stream)
{
    const int32_t value = ReadSignedInt(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

double CC_CDECL S4R_ReadTokenAsDouble(io::stream::TextReader *stream)
{
    const double value = ReadTokenAsDouble(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint8_t CC_CDECL S4R_ReadEscapedByte(io::stream::TextReader *stream)
{
    const uint8_t value = ReadEscapedByte(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

uint8_t CC_CDECL S4R_ReadBoolByte(io::stream::TextReader *stream)
{
    const uint8_t value = ReadBoolByte(*stream);
    S4R_NO_TAIL_JUMP();
    return value;
}

}
}

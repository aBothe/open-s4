/* io/stream/TextWriter.hpp - the text of a savegame chunk in memory: the values and characters appended one after the
 * other, formatted as the std::ostrstream of MSVCP60 that the original uses formats them with its default flags: integers
 * in decimal, a bool as 0 or 1, a char as the character, without any width or separator. The text grows as needed and is
 * freed with the writer. */
#ifndef S4R_IO_STREAM_TEXTWRITER_HPP
#define S4R_IO_STREAM_TEXTWRITER_HPP

#include "msvc6.h"

namespace io::stream {

class TextWriter {
public:
    TextWriter() = default;
    ~TextWriter();
    TextWriter(const TextWriter &) = delete;
    TextWriter &operator=(const TextWriter &) = delete;

    /* the text and its length; not terminated unless a '\0' was put; null while nothing was written */
    const char *Data() const { return data_; }
    size_t Size() const { return size_; }

    TextWriter &Put(char c) { Append(&c, 1); return *this; }
    void Append(const char *text, size_t length);

    /* a bool given as a dword whose low byte is the value */
    TextWriter &PutBoolByte(uint32_t value);
    /* 0x460900: ' ', the float with 18 significant digits (%.18g), ' '. NaN and the infinities are written as 0. */
    TextWriter &PutFloatBits(uint32_t bits);

private:
    char *data_ = nullptr;
    size_t size_ = 0;
    size_t capacity_ = 0;
};

TextWriter &operator<<(TextWriter &writer, char value);
TextWriter &operator<<(TextWriter &writer, bool value);
TextWriter &operator<<(TextWriter &writer, short value);
TextWriter &operator<<(TextWriter &writer, uint16_t value);
TextWriter &operator<<(TextWriter &writer, int value);
TextWriter &operator<<(TextWriter &writer, unsigned value);
TextWriter &operator<<(TextWriter &writer, unsigned long value);

/* any other type is an error: the caller says by a cast what is written */
template <class T> TextWriter &operator<<(TextWriter &writer, T value) = delete;

}

/* 0x460900 (cdecl): the hook thunk of TextWriter::PutFloatBits */
void CC_CDECL S4R_OStream_OutFloatBits(io::stream::TextWriter *writer, uint32_t bits);

#endif

/* io/stream/TextWriter.cpp - see TextWriter.hpp. The numbers are formatted with the C runtime's sprintf, as num_put of
 * MSVCP60 formats them. */
#include "io/stream/TextWriter.hpp"
#include "msvc6_crt.h"
#include "util/BoundedText.hpp"

namespace io::stream {

namespace {

/* the first allocation: the size the savegame writer's streams start with */
constexpr size_t kFirstCapacity = 0x40000;

/* _fpclass: signalling and quiet NaN, negative and positive infinity */
constexpr int kNotFinite = 0x1 | 0x2 | 0x4 | 0x200;

/* the longest number: "-4294967295" or a float with 18 digits and an exponent */
constexpr size_t kNumberCapacity = 64;

void AppendSigned(TextWriter &writer, long value)
{
    char number[kNumberCapacity];
    writer.Append(number, static_cast<size_t>(util::FormatText(number, "%ld", value)));
}

void AppendUnsigned(TextWriter &writer, unsigned long value)
{
    char number[kNumberCapacity];
    writer.Append(number, static_cast<size_t>(util::FormatText(number, "%lu", value)));
}

}

TextWriter::~TextWriter()
{
    msvc6::OperatorDelete(data_);
}

void TextWriter::Append(const char *text, size_t length)
{
    if (size_ + length > capacity_) {
        size_t capacity = capacity_ == 0 ? kFirstCapacity : capacity_ * 2;
        while (capacity < size_ + length)
            capacity *= 2;
        char *const data = static_cast<char *>(msvc6::OperatorNew(capacity));
        __builtin_memcpy(data, data_, size_);
        msvc6::OperatorDelete(data_);
        data_ = data;
        capacity_ = capacity;
    }
    __builtin_memcpy(data_ + size_, text, length);
    size_ += length;
}

TextWriter &TextWriter::PutBoolByte(uint32_t value)
{
    return Put(static_cast<uint8_t>(value) != 0 ? '1' : '0');
}

TextWriter &TextWriter::PutFloatBits(uint32_t bits)
{
    double value = static_cast<double>(__builtin_bit_cast(float, bits));
    if (crt_fpclass(value) & kNotFinite)
        value = 0.0;
    char number[kNumberCapacity];
    const int length = util::FormatText(number, "%.18g", value);
    Put(' ');
    Append(number, static_cast<size_t>(length));
    return Put(' ');
}

TextWriter &operator<<(TextWriter &writer, char value)
{
    return writer.Put(value);
}

TextWriter &operator<<(TextWriter &writer, bool value)
{
    return writer.Put(value ? '1' : '0');
}

TextWriter &operator<<(TextWriter &writer, short value)
{
    AppendSigned(writer, value);
    return writer;
}

TextWriter &operator<<(TextWriter &writer, uint16_t value)
{
    AppendUnsigned(writer, value);
    return writer;
}

TextWriter &operator<<(TextWriter &writer, int value)
{
    AppendSigned(writer, value);
    return writer;
}

TextWriter &operator<<(TextWriter &writer, unsigned value)
{
    AppendUnsigned(writer, value);
    return writer;
}

TextWriter &operator<<(TextWriter &writer, unsigned long value)
{
    AppendUnsigned(writer, value);
    return writer;
}

}

/* 0x460900 (cdecl, ret 0) */
void CC_CDECL S4R_OStream_OutFloatBits(io::stream::TextWriter *writer, uint32_t bits)
{
    writer->PutFloatBits(bits);
    S4R_NO_TAIL_JUMP();
}

/* io/stream/TextReader.cpp - see TextReader.hpp. The numbers are collected as num_get of MSVCP60 collects them (decimal,
 * without leading zeros, at most 31 characters) and converted with the C runtime's strtol / strtoul. */
#include "io/stream/TextReader.hpp"
#include "msvc6_crt.h"
#include "thrown/ios_base.hpp"

namespace io::stream {

namespace {

bool IsBlank(char c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}

bool IsDigit(char c)
{
    return c >= '0' && c <= '9';
}

}

void TextReader::AddState(int bits)
{
    if (bits == 0)
        return;
    state_ |= bits;
    if (Failed())
        throw std::ios_base::failure();
}

/* istream::ipfx: every state, the end state too, lets the next read fail */
bool TextReader::StartRead(bool skipBlanks)
{
    if (state_ != 0) {
        AddState(kFail);
        return false;
    }
    if (skipBlanks && skipBlanks_) {
        while (!AtEnd() && IsBlank(text_[position_]))
            ++position_;
    }
    return true;
}

TextReader &TextReader::ReadCharacter(char &value)
{
    if (!StartRead(true))
        return *this;
    if (AtEnd()) {
        AddState(kEnd | kFail);
        return *this;
    }
    value = text_[position_++];
    return *this;
}

TextReader &TextReader::Read(char *destination, int count)
{
    if (!StartRead(false))
        return *this;
    int copied = 0;
    while (copied < count && !AtEnd())
        destination[copied++] = text_[position_++];
    if (copied != count)
        AddState(kEnd | kFail);
    return *this;
}

/* the characters of a number: the sign and the digits without leading zeros ("0" for zeros only), empty when there is no
 * digit */
void TextReader::ReadNumberText(char (&number)[kNumberCapacity])
{
    size_t size = 0;
    if (!AtEnd() && (text_[position_] == '+' || text_[position_] == '-'))
        number[size++] = text_[position_++];

    bool digits = false;
    bool stored = false;
    while (!AtEnd() && IsDigit(text_[position_])) {
        const char c = text_[position_++];
        if ((stored || c != '0') && size < kNumberCapacity - 1) {
            number[size++] = c;
            stored = true;
        }
        digits = true;
    }

    if (!digits)
        size = 0;
    else if (!stored)
        number[size++] = '0';
    number[size] = '\0';
}

long TextReader::ReadSigned(bool &converted)
{
    char number[kNumberCapacity];
    ReadNumberText(number);
    *crt_errno() = 0;
    char *end = nullptr;
    const long value = crt_strtol(number, &end, 10);
    converted = end != number && *crt_errno() == 0;
    return value;
}

/* negates: a leading '-' is taken off before the conversion and the range check, then the value is negated */
uint32_t TextReader::ReadUnsigned(uint32_t maximum, bool negates, bool &converted)
{
    char number[kNumberCapacity];
    ReadNumberText(number);
    const bool negative = negates && number[0] == '-';
    const char *const start = negative ? number + 1 : number;
    *crt_errno() = 0;
    char *end = nullptr;
    const uint32_t value = crt_strtoul(start, &end, 10);
    converted = end != start && *crt_errno() == 0 && value <= maximum;
    return negative ? 0u - value : value;
}

void TextReader::FinishNumber(bool converted)
{
    AddState((AtEnd() ? kEnd : 0) | (converted ? 0 : kFail));
}

void TextReader::ReadValue(bool &value)
{
    if (!StartRead(true))
        return;
    bool converted = false;
    const uint32_t number = ReadUnsigned(1, false, converted);
    if (converted)
        value = number != 0;
    FinishNumber(converted);
}

void TextReader::ReadValue(short &value)
{
    if (!StartRead(true))
        return;
    bool converted = false;
    const long number = ReadSigned(converted);
    converted = converted && number >= -32768 && number <= 32767;
    if (converted)
        value = static_cast<short>(number);
    FinishNumber(converted);
}

void TextReader::ReadValue(uint16_t &value)
{
    if (!StartRead(true))
        return;
    bool converted = false;
    const uint32_t number = ReadUnsigned(0xFFFF, true, converted);
    if (converted)
        value = static_cast<uint16_t>(number);
    FinishNumber(converted);
}

void TextReader::ReadValue(int &value)
{
    if (!StartRead(true))
        return;
    bool converted = false;
    const long number = ReadSigned(converted);
    if (converted)
        value = static_cast<int>(number);
    FinishNumber(converted);
}

void TextReader::ReadValue(unsigned &value)
{
    if (!StartRead(true))
        return;
    bool converted = false;
    const uint32_t number = ReadUnsigned(0xFFFFFFFFu, true, converted);
    if (converted)
        value = number;
    FinishNumber(converted);
}

void TextReader::ReadValue(unsigned long &value)
{
    if (!StartRead(true))
        return;
    bool converted = false;
    const uint32_t number = ReadUnsigned(0xFFFFFFFFu, false, converted);
    if (converted)
        value = number;
    FinishNumber(converted);
}

long TextReader::Position() const
{
    if (Failed() || length_ == 0)
        return -1;
    return static_cast<long>(position_);
}

void TextReader::Seek(long position)
{
    if (Failed() || length_ == 0 || position < 0 || static_cast<size_t>(position) > length_)
        return;
    position_ = static_cast<size_t>(position);
}

}

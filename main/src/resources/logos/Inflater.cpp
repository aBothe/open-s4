/* resources/logos/Inflater.cpp - see Inflater.hpp. */
#include "resources/logos/Inflater.hpp"
#include "util/Adler32.hpp"

namespace resources::logos {

Inflater::Inflater(const uint8_t *input, uint32_t inputLength, uint8_t *output, uint32_t outputLength)
    : m_input(input), m_inputLength(inputLength), m_inputPosition(0), m_output(output), m_outputLength(outputLength),
      m_outputPosition(0), m_bitBuffer(0), m_bitCount(0), m_exhausted(false)
{
}

/* the next count bits (at most 16), least significant first */
uint32_t Inflater::Bits(int count)
{
    while (m_bitCount < count) {
        if (m_inputPosition >= m_inputLength) {
            m_exhausted = true;
            return 0;
        }
        m_bitBuffer |= static_cast<uint32_t>(m_input[m_inputPosition++]) << m_bitCount;
        m_bitCount += 8;
    }
    const uint32_t value = m_bitBuffer & ((1u << count) - 1);
    m_bitBuffer >>= count;
    m_bitCount -= count;
    return value;
}

/* canonical Huffman decoding, one bit at a time; -1 for a code that does not exist */
int Inflater::Decode(const HuffmanCode &code)
{
    int value = 0;
    int first = 0;
    int index = 0;
    for (int length = 1; length <= kMaximumCodeLength; length++) {
        value |= static_cast<int>(Bits(1));
        if (m_exhausted)
            return -1;
        const int count = code.count[length];
        if (value - first < count)
            return code.symbol[index + value - first];
        index += count;
        first = (first + count) << 1;
        value <<= 1;
    }
    return -1;
}

/* false for an over-subscribed set of lengths */
bool Inflater::Construct(HuffmanCode &code, const uint8_t *lengths, int symbols)
{
    for (uint16_t &count : code.count)
        count = 0;
    for (int symbol = 0; symbol < symbols; symbol++)
        code.count[lengths[symbol]]++;
    int left = 1;
    for (int length = 1; length <= kMaximumCodeLength; length++) {
        left = (left << 1) - code.count[length];
        if (left < 0)
            return false;
    }
    uint16_t offset[kMaximumCodeLength + 1];
    offset[1] = 0;
    for (int length = 1; length < kMaximumCodeLength; length++)
        offset[length + 1] = static_cast<uint16_t>(offset[length] + code.count[length]);
    for (int symbol = 0; symbol < symbols; symbol++)
        if (lengths[symbol] != 0)
            code.symbol[offset[lengths[symbol]]++] = static_cast<uint16_t>(symbol);
    return true;
}

bool Inflater::Emit(uint8_t value)
{
    if (m_outputPosition >= m_outputLength)
        return false;
    m_output[m_outputPosition++] = value;
    return true;
}

Inflater::Result Inflater::StoredBlock()
{
    m_bitBuffer = 0;
    m_bitCount = 0;
    uint32_t length = Bits(16);
    const uint32_t complement = Bits(16);
    if (m_exhausted || length != (~complement & 0xFFFF))
        return Result::Error;
    while (length-- > 0) {
        const uint8_t value = static_cast<uint8_t>(Bits(8));
        if (m_exhausted)
            return Result::Error;
        if (!Emit(value))
            return Result::OutputFull;
    }
    return Result::More;
}

Inflater::Result Inflater::CodedBlock(const HuffmanCode &literals, const HuffmanCode &distances)
{
    static const uint16_t kLengthBase[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67,
                                             83, 99, 115, 131, 163, 195, 227, 258};
    static const uint8_t kLengthExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5,
                                             5, 5, 5, 0};
    static const uint16_t kDistanceBase[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513,
                                               769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    static const uint8_t kDistanceExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10,
                                               11, 11, 12, 12, 13, 13};
    for (;;) {
        int symbol = Decode(literals);
        if (symbol < 0)
            return Result::Error;
        if (symbol < 256) {
            if (!Emit(static_cast<uint8_t>(symbol)))
                return Result::OutputFull;
            continue;
        }
        if (symbol == 256)
            return Result::More;
        symbol -= 257;
        if (symbol >= 29)
            return Result::Error;
        uint32_t length = kLengthBase[symbol] + Bits(kLengthExtra[symbol]);
        const int distanceSymbol = Decode(distances);
        if (distanceSymbol < 0 || distanceSymbol >= 30)
            return Result::Error;
        const uint32_t distance = kDistanceBase[distanceSymbol] + Bits(kDistanceExtra[distanceSymbol]);
        if (m_exhausted || distance > m_outputPosition)
            return Result::Error;
        while (length-- > 0) {
            if (m_outputPosition >= m_outputLength)
                return Result::OutputFull;
            m_output[m_outputPosition] = m_output[m_outputPosition - distance];
            m_outputPosition++;
        }
    }
}

Inflater::Result Inflater::FixedBlock()
{
    uint8_t lengths[kLiteralSymbols];
    for (int symbol = 0; symbol < kLiteralSymbols; symbol++)
        lengths[symbol] = symbol < 144 ? 8 : symbol < 256 ? 9 : symbol < 280 ? 7 : 8;
    HuffmanCode literals;
    Construct(literals, lengths, kLiteralSymbols);
    for (int symbol = 0; symbol < kDistanceSymbols; symbol++)
        lengths[symbol] = 5;
    HuffmanCode distances;
    Construct(distances, lengths, kDistanceSymbols);
    return CodedBlock(literals, distances);
}

Inflater::Result Inflater::DynamicBlock()
{
    static const uint8_t kOrder[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    const int literalCount = static_cast<int>(Bits(5)) + 257;
    const int distanceCount = static_cast<int>(Bits(5)) + 1;
    const int lengthCodeCount = static_cast<int>(Bits(4)) + 4;
    if (m_exhausted || literalCount > 286 || distanceCount > 30)
        return Result::Error;

    uint8_t lengths[kLiteralSymbols + kDistanceSymbols] = {};
    for (int i = 0; i < lengthCodeCount; i++)
        lengths[kOrder[i]] = static_cast<uint8_t>(Bits(3));
    HuffmanCode lengthCode;
    if (!Construct(lengthCode, lengths, 19))
        return Result::Error;

    int index = 0;
    while (index < literalCount + distanceCount) {
        const int symbol = Decode(lengthCode);
        if (symbol < 0)
            return Result::Error;
        if (symbol < 16) {
            lengths[index++] = static_cast<uint8_t>(symbol);
            continue;
        }
        uint8_t repeated = 0;
        int repeat;
        if (symbol == 16) {
            if (index == 0)
                return Result::Error;
            repeated = lengths[index - 1];
            repeat = 3 + static_cast<int>(Bits(2));
        } else if (symbol == 17) {
            repeat = 3 + static_cast<int>(Bits(3));
        } else {
            repeat = 11 + static_cast<int>(Bits(7));
        }
        if (index + repeat > literalCount + distanceCount)
            return Result::Error;
        while (repeat-- > 0)
            lengths[index++] = repeated;
    }
    if (m_exhausted || lengths[256] == 0)
        return Result::Error;

    HuffmanCode literals;
    HuffmanCode distances;
    if (!Construct(literals, lengths, literalCount) || !Construct(distances, lengths + literalCount, distanceCount))
        return Result::Error;
    return CodedBlock(literals, distances);
}

bool Inflater::Run()
{
    const uint32_t method = Bits(8);
    const uint32_t flags = Bits(8);
    if (m_exhausted || (method & 0xF) != 8 || (method >> 4) > 7 || ((method << 8) + flags) % 31 != 0 || (flags & 0x20) != 0)
        return false;

    uint32_t isLast;
    do {
        isLast = Bits(1);
        const uint32_t type = Bits(2);
        if (m_exhausted)
            return false;
        const Result result = type == 0 ? StoredBlock() : type == 1 ? FixedBlock() : type == 2 ? DynamicBlock()
                                                                                              : Result::Error;
        if (result == Result::OutputFull)
            return true;
        if (result == Result::Error || m_exhausted)
            return false;
    } while (!isLast);

    if (m_outputPosition != m_outputLength)
        return false;
    m_bitBuffer = 0;
    m_bitCount = 0;
    uint32_t checksum = 0;
    for (int i = 0; i < 4; i++)
        checksum = (checksum << 8) | Bits(8);
    return !m_exhausted && checksum == util::Adler32(m_output, m_outputLength, 1);
}

}

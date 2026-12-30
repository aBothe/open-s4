/* resources/logos/Inflater.hpp - decompresses a zlib stream (RFC 1950 and 1951); stands in for the zlib 1.1.3 that
   RTComp.dll links statically */
#ifndef S4R_INFLATER_HPP
#define S4R_INFLATER_HPP

#include "msvc6.h"

namespace resources::logos {

class Inflater final {
public:
    Inflater(const uint8_t *input, uint32_t inputLength, uint8_t *output, uint32_t outputLength);

    /* Fills the whole output. False if the stream is damaged or ends too early; its checksum is checked if the stream
       ends with the output. Data beyond the output is ignored (libpng only warns about it). */
    bool Run();

private:
    static constexpr int kMaximumCodeLength = 15;
    static constexpr int kLiteralSymbols = 288;
    static constexpr int kDistanceSymbols = 32;

    struct HuffmanCode {
        uint16_t count[kMaximumCodeLength + 1]; /* codes per length */
        uint16_t symbol[kLiteralSymbols];       /* symbols ordered by code */
    };

    enum class Result { More, OutputFull, Error };

    uint32_t Bits(int count);
    int      Decode(const HuffmanCode &code);
    static bool Construct(HuffmanCode &code, const uint8_t *lengths, int symbols);
    bool     Emit(uint8_t value);
    Result   StoredBlock();
    Result   CodedBlock(const HuffmanCode &literals, const HuffmanCode &distances);
    Result   FixedBlock();
    Result   DynamicBlock();

    const uint8_t *m_input;
    uint32_t       m_inputLength;
    uint32_t       m_inputPosition;
    uint8_t       *m_output;
    uint32_t       m_outputLength;
    uint32_t       m_outputPosition;
    uint32_t       m_bitBuffer;
    int            m_bitCount;
    bool           m_exhausted; /* a read past the input */
};

}

#endif

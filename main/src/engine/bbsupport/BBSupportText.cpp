/*
 * BBSupportText.cpp - body of engine::bbsupport::BBSupportText (BB_Support.dll, 0x18003872). See BBSupportText.hpp.
 */
#include "msvc6.h"
#include "engine/bbsupport/BBSupportText.hpp"

namespace engine {
namespace bbsupport {

/* 0x18003872: edx = text; eax = -1; the three characters c0, c1, c2 (movzx) must give (c - '0') < 10 as signed values; then
   eax = c2 + 2 * (5 * c1 + 50 * c0) - 5328 (lea chain) */
int32_t BBSupportText::ParseThreeDigitNumber(const char *text)
{
    const int32_t asciiZero = 0x30;
    const int32_t digitLimit = 10;
    const int32_t sumOfAsciiZeros = 0x14D0; /* 100 * '0' + 10 * '0' + '0' */
    int32_t result = -1;
    if (text == nullptr) {
        return result;
    }
    const int32_t first = static_cast<uint8_t>(text[0]);
    const int32_t second = static_cast<uint8_t>(text[1]);
    const int32_t third = static_cast<uint8_t>(text[2]);
    if (first - asciiZero >= digitLimit) {
        return result;
    }
    if (second - asciiZero >= digitLimit) {
        return result;
    }
    if (third - asciiZero >= digitLimit) {
        return result;
    }
    result = third + 10 * second + 100 * first - sumOfAsciiZeros;
    return result;
}

/* ---- hook thunk ---- */

int32_t CC_CDECL S4R_BBSupportText_ParseThreeDigitNumber(const char *text)
{
    int32_t result = BBSupportText::ParseThreeDigitNumber(text);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace bbsupport */
} /* namespace engine */

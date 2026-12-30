/* crt/DecimalDigits.cpp - MSVCRT.DLL's $I10_OUTPUT, written from its listing.
 *
 * The value is scaled into [0.1, 1) with a 96-bit floating-point format whose products drop the lower partial
 * products, and the digits come from that approximation: 354.714447021484375 gives "35471444702148437", not the
 * "..438" of exact rounding. The text saves depend on it. */
#include "crt/DecimalDigits.hpp"

#include <stdint.h>

namespace crt {
namespace {

/* msvcrt's _LDBL12: word[0..4] the mantissa (80 bits, the low word first), word[5] sign and exponent */
struct Extended {
    uint16_t word[6];

    uint32_t Double(int first) const { return word[first] | static_cast<uint32_t>(word[first + 1]) << 16; }

    void SetDouble(int first, uint32_t value)
    {
        word[first] = static_cast<uint16_t>(value);
        word[first + 1] = static_cast<uint16_t>(value >> 16);
    }

    bool HasNoMantissa() const { return (Double(4) & 0x7FFFFFFFu) == 0 && Double(2) == 0 && Double(0) == 0; }

    void Clear()
    {
        for (uint16_t &each : word)
            each = 0;
    }

    void Multiply(const Extended &factor);
};

/* 10^(n * 8^group) for n = 1..7, group = 0..2 (msvcrt's _pow10pos and _pow10neg) */
const Extended kPowersOfTen[21] = {
    {{0x0000, 0x0000, 0x0000, 0x0000, 0xA000, 0x4002}}, {{0x0000, 0x0000, 0x0000, 0x0000, 0xC800, 0x4005}},
    {{0x0000, 0x0000, 0x0000, 0x0000, 0xFA00, 0x4008}}, {{0x0000, 0x0000, 0x0000, 0x0000, 0x9C40, 0x400C}},
    {{0x0000, 0x0000, 0x0000, 0x0000, 0xC350, 0x400F}}, {{0x0000, 0x0000, 0x0000, 0x0000, 0xF424, 0x4012}},
    {{0x0000, 0x0000, 0x0000, 0x8000, 0x9896, 0x4016}}, {{0x0000, 0x0000, 0x0000, 0x2000, 0xBEBC, 0x4019}},
    {{0x0000, 0x0000, 0x0400, 0xC9BF, 0x8E1B, 0x4034}}, {{0x0000, 0xA100, 0xCCED, 0x1BCE, 0xD3C2, 0x404E}},
    {{0xF020, 0xB59E, 0x2B70, 0xADA8, 0x9DC5, 0x4069}}, {{0x5DD0, 0x25FD, 0x1AE5, 0x4F8E, 0xEB19, 0x4083}},
    {{0x9671, 0x95D7, 0x0E43, 0x8D05, 0xAF29, 0x409E}}, {{0xBFF9, 0x44A0, 0x81ED, 0x8F12, 0x8281, 0x40B9}},
    {{0x3CBF, 0xA6D5, 0xFFCF, 0x1F49, 0xC278, 0x40D3}}, {{0xC66F, 0x8CE0, 0x80E9, 0x47C9, 0x93BA, 0x41A8}},
    {{0x85BC, 0x556B, 0x3927, 0xF78D, 0xE070, 0x427C}}, {{0xDDBC, 0xDE8E, 0x9DF9, 0xEBFB, 0xAA7E, 0x4351}},
    {{0xE6A1, 0xE376, 0xF2CC, 0x2F29, 0x8184, 0x4426}}, {{0x1028, 0xAA17, 0xAEF8, 0xE310, 0xC4C5, 0x44FA}},
    {{0xA7EB, 0xF3D4, 0xEBF7, 0x4AE1, 0x957A, 0x45CF}},
};
const Extended kInversePowersOfTen[21] = {
    {{0xCCCD, 0xCCCD, 0xCCCC, 0xCCCC, 0xCCCC, 0x3FFB}}, {{0x3D71, 0xD70A, 0x70A3, 0x0A3D, 0xA3D7, 0x3FF8}},
    {{0x645A, 0xDF3B, 0x8D4F, 0x6E97, 0x8312, 0x3FF5}}, {{0xD3C3, 0x652C, 0xE219, 0x1758, 0xD1B7, 0x3FF1}},
    {{0x0FD0, 0x8423, 0x1B47, 0xAC47, 0xA7C5, 0x3FEE}}, {{0xA640, 0x69B6, 0xAF6C, 0xBD05, 0x8637, 0x3FEB}},
    {{0x3D33, 0x42BC, 0xE57A, 0x94D5, 0xD6BF, 0x3FE7}}, {{0xFDC2, 0xCEFD, 0x8461, 0x7711, 0xABCC, 0x3FE4}},
    {{0x4C2F, 0xE15B, 0xC44D, 0x94BE, 0xE695, 0x3FC9}}, {{0xC492, 0x3B53, 0x4475, 0x14CD, 0x9ABE, 0x3FAF}},
    {{0x67DE, 0x94BA, 0x4539, 0x1EAD, 0xCFB1, 0x3F94}}, {{0x2324, 0xE2C6, 0xBABC, 0x313B, 0x8B61, 0x3F7A}},
    {{0x5561, 0xC159, 0xB17E, 0x7C53, 0xBB12, 0x3F5F}}, {{0xEED7, 0x8D2F, 0xBE06, 0x8592, 0xFB15, 0x3F44}},
    {{0x3F24, 0xE9A5, 0xA539, 0xEA27, 0xA87F, 0x3F2A}}, {{0xAC7D, 0xE4A1, 0x64BC, 0x467C, 0xDDD0, 0x3E55}},
    {{0x7B63, 0xCC06, 0x5423, 0x8377, 0x91FF, 0x3D81}}, {{0xFA91, 0x193A, 0x637A, 0x4325, 0xC031, 0x3CAC}},
    {{0x8921, 0x38D1, 0x4782, 0xB897, 0xFD00, 0x3BD7}}, {{0x88DC, 0x0858, 0xB11B, 0xE3E8, 0xA686, 0x3B03}},
    {{0x84C6, 0x4245, 0xB607, 0x7599, 0xDB37, 0x3A2E}},
};
const Extended kOneTenth = {{0xCCCC, 0xCCCC, 0xCCCC, 0xCCCC, 0xCCCC, 0x3FFB}};

void Extended::Multiply(const Extended &factor)
{
    const uint16_t sign = static_cast<uint16_t>((factor.word[5] ^ word[5]) & 0x8000);
    const unsigned own = word[5] & 0x7FFFu;
    const unsigned other = factor.word[5] & 0x7FFFu;
    unsigned       exponent = (own + other) & 0xFFFFu;
    if (own >= 0x7FFF || other >= 0x7FFF || exponent > 0xBFFD) {
        Clear();
        SetDouble(4, sign != 0 ? 0xFFFF8000u : 0x7FFF8000u);
        return;
    }
    if (exponent <= 0x3FBF) {
        Clear();
        return;
    }
    if (own == 0) {
        ++exponent;
        if (HasNoMantissa()) {
            word[5] = 0;
            return;
        }
    }
    if (other == 0) {
        ++exponent;
        if (factor.HasNoMantissa()) {
            Clear();
            return;
        }
    }

    Extended product = {};
    for (int column = 0; column < 5; ++column) {
        for (int i = 0; i < 5 - column; ++i) {
            const uint32_t part = static_cast<uint32_t>(word[column + i]) * factor.word[4 - i];
            const uint32_t sum = product.Double(column) + part;
            if (sum < part)
                ++product.word[column + 2];
            product.SetDouble(column, sum);
        }
    }

    uint32_t low = product.Double(0), middle = product.Double(2), high = product.Double(4);
    int16_t  power = static_cast<int16_t>(exponent + 0xC002u);
    while (power > 0 && (high & 0x80000000u) == 0) { /* normalise */
        high = (high << 1) | (middle >> 31);
        middle = (middle << 1) | (low >> 31);
        low <<= 1;
        --power;
    }
    if (power <= 0) { /* a denormal */
        --power;
        if (power < 0) {
            unsigned sticky = 0;
            for (unsigned shift = static_cast<uint16_t>(-power); shift != 0; --shift) {
                sticky += low & 1u;
                low = (low >> 1) | (middle << 31);
                middle = (middle >> 1) | (high << 31);
                high >>= 1;
            }
            power = 0;
            if (sticky != 0)
                low |= 1u;
        }
    }
    product.SetDouble(0, low);
    product.SetDouble(2, middle);
    product.SetDouble(4, high);

    unsigned result = static_cast<uint16_t>(power);
    if (product.word[0] > 0x8000 || (low & 0x1FFFFu) == 0x18000u) { /* round up */
        uint32_t first = product.Double(1), second = product.Double(3);
        if (first != 0xFFFFFFFFu) {
            ++first;
        } else {
            first = 0;
            if (second != 0xFFFFFFFFu) {
                ++second;
            } else {
                second = 0;
                if (product.word[5] != 0xFFFF) {
                    ++product.word[5];
                } else {
                    product.word[5] = 0x8000;
                    ++result;
                }
            }
        }
        product.SetDouble(1, first);
        product.SetDouble(3, second);
    }
    if ((result & 0xFFFFu) >= 0x7FFF) {
        Clear();
        SetDouble(4, sign != 0 ? 0xFFFF8000u : 0x7FFF8000u);
        return;
    }
    for (int i = 0; i < 5; ++i)
        word[i] = product.word[i + 1];
    word[5] = static_cast<uint16_t>(result | sign);
}

void ScaleByPowerOfTen(Extended &value, int power)
{
    const Extended *table = kPowersOfTen;
    if (power < 0) {
        power = -power;
        table = kInversePowersOfTen;
    }
    for (int group = 0; power != 0; ++group, power >>= 3) {
        const int digit = power & 7;
        if (digit == 0)
            continue;
        Extended factor = table[group * 7 + digit - 1];
        if (factor.word[0] >= 0x8000)
            factor.SetDouble(1, factor.Double(1) - 1u);
        value.Multiply(factor);
    }
}

} /* namespace */

DecimalDigits::DecimalDigits(double value) : point(0)
{
    const uint64_t bits = __builtin_bit_cast(uint64_t, value);
    negative = (bits >> 63) != 0;
    for (int i = 0; i < kCount + 1; ++i)
        digits[i] = '0';
    digits[kCount] = '\0';
    digits[kCount + 1] = '\0';
    const uint32_t biased = static_cast<uint32_t>(bits >> 52) & 0x7FFu;
    const uint64_t fraction = bits & 0xFFFFFFFFFFFFFull;
    if (biased == 0x7FF) {
        const char *name = "1#QNAN";
        if (fraction == 0)
            name = "1#INF";
        else if (negative && fraction == 0x8000000000000ull)
            name = "1#IND";
        else if ((fraction & 0x8000000000000ull) == 0)
            name = "1#SNAN";
        for (int i = 0; name[i] != '\0'; ++i)
            digits[i] = name[i];
        point = 1;
        return;
    }
    if (biased == 0 && fraction == 0)
        return;

    uint64_t mantissa = fraction << 11;
    int      exponent = static_cast<int>(biased) + 0x3C00;
    if (biased == 0) {
        exponent = 0x3C01;
        while ((mantissa >> 63) == 0) {
            mantissa <<= 1;
            --exponent;
        }
    } else {
        mantissa |= 1ull << 63;
    }
    Extended number = {{0, static_cast<uint16_t>(mantissa), static_cast<uint16_t>(mantissa >> 16),
                        static_cast<uint16_t>(mantissa >> 32), static_cast<uint16_t>(mantissa >> 48),
                        static_cast<uint16_t>(exponent)}};

    /* the estimate of the decimal exponent from the binary one and the top byte */
    const int estimate = (exponent >> 8) + static_cast<int>(mantissa >> 56) * 2;
    int decimalExponent = static_cast<int16_t>((estimate * 0x4D + exponent * 0x4D10 - 0x134312F4) >> 16);
    ScaleByPowerOfTen(number, -decimalExponent);
    if (number.word[5] >= 0x3FFF) {
        ++decimalExponent;
        number.Multiply(kOneTenth);
    }

    /* a fixed-point number with 88 fraction bits: each times ten gives the next digit in the top byte */
    uint32_t low = number.Double(0) << 8;
    uint32_t middle = (number.Double(2) << 8) | (number.Double(0) >> 24);
    uint32_t high = (static_cast<uint32_t>(number.word[4]) << 8) | (number.Double(2) >> 24);
    if (number.word[5] < 0x3FFE) {
        for (unsigned shift = (0x3FFEu - number.word[5]) & 0xFFu; shift != 0; --shift) {
            low = (low >> 1) | (middle << 31);
            middle = (middle >> 1) | (high << 31);
            high >>= 1;
        }
    }
    point = decimalExponent;
    char text[kCount + 2];
    for (int i = 0; i < kCount + 1; ++i) {
        const uint64_t first = static_cast<uint64_t>(low) * 10u;
        const uint64_t second = static_cast<uint64_t>(middle) * 10u + (first >> 32);
        high = high * 10u + static_cast<uint32_t>(second >> 32);
        low = static_cast<uint32_t>(first);
        middle = static_cast<uint32_t>(second);
        text[i] = static_cast<char>('0' + (high >> 24));
        high &= 0x00FFFFFFu;
    }

    /* the eighteenth digit rounds half up; zeros at the end are dropped */
    int  length = kCount;
    if (text[kCount] >= '5') {
        while (length > 0 && text[length - 1] == '9')
            --length;
        if (length == 0) {
            text[0] = '0';
            length = 1;
            ++point;
        }
        ++text[length - 1];
    } else {
        while (length > 0 && text[length - 1] == '0')
            --length;
        if (length == 0) {
            point = 0;
            return;
        }
    }
    for (int i = 0; i < length; ++i)
        digits[i] = text[i];
}

} /* namespace crt */

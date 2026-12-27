/**
 * @file HexDigits.cpp
 * @brief util::WriteHexDigitsBackward (0x5A1C50): the hexadecimal digits of a number, written backwards into a buffer
 */

#include "util/HexDigits.hpp"

namespace {
/* the digit table of the original (0x604FA0, sixteen bytes) */
constexpr char kHexDigits[] = "0123456789ABCDEF";
} // namespace

namespace util {

/* 0x5A1C50 (cdecl, three stack arguments: the value, the buffer, its size; plain ret; returns eax = the cursor).
 * The original divides by 16 with the usual signed rounding (cdq, and 0xF, add, sar 4); a value above zero never gets a
 * negative step, so the four low bits are the digit and a logical shift gives the same result. */
char *WriteHexDigitsBackward(int32_t value, char *buffer, int32_t size)
{
    char *cursor = buffer + size - 2;
    buffer[size - 1] = 0;
    for (; value > 0; value >>= 4)
        *cursor-- = kHexDigits[value & 0xF];
    return cursor;
}

} // namespace util

char *CC_CDECL S4R_WriteHexDigitsBackward(int32_t value, char *buffer, int32_t size)
{
    char *const cursor = util::WriteHexDigitsBackward(value, buffer, size);
    S4R_NO_TAIL_JUMP();
    return cursor;
}

/*
 * Cipher_Xor.cpp - two more members of CBlockCipher (io/Cipher.hpp): the string version of the keystream xor and the
 * single-register keystream byte. Both are unreferenced in S4_Main.exe (no direct call, no data reference).
 */
#include "s4.h"
#include "io/Cipher.hpp"
#include "msvc6/LengthError.hpp"

using io::CBlockCipher;
using msvc6::MsvcString;

namespace io {

/* The inlined non-const operator[] of MSVC6 that the string version (0x5899A0) runs before each element access:
 * a buffer shared with another string (refcount byte not 0 and not 0xFF) is copied with _Copy(len) after the length check
 * (_Xlen when len > npos - 2); the buffer is then marked frozen (refcount 0xFF). The caller passes a non-null buffer and a
 * length that is not 0 (the loop runs only for i < len). */
static void FreezeTextForWrite(MsvcString *text)
{
    uint8_t count = (uint8_t)text->ptr[-1];
    if (count != 0 && count != 0xFF) {
        if (text->len > msvc6::MsvcString::npos - 2)
            msvc6::ThrowLengthError();
        text->Copy(text->len);
    }
    if (text->ptr)
        text->ptr[-1] = (char)0xFF;
}

/* 0x5899A0 (thiscall, two arguments: the key string, the text string; ret 8; returns the text length in eax):
 * SetKey(key), then every byte of text is xored with the next keystream byte, in place. The length is read once after
 * the key setup; each element is reached through the freezing operator[] (see FreezeTextForWrite). A zero-length or
 * negative length skips the loop. Encrypting and decrypting are the same operation (the keystream is xored). The
 * function's name is a guess from its use. */
int32_t CBlockCipher::XorStringWithKey(const MsvcString *key, MsvcString *text)
{
    SetKey(key);
    const int32_t length = (int32_t)text->len;
    for (int32_t i = 0; i < length; i++) {
        uint8_t *element = (uint8_t *)msvc6::MsvcString::Nullstr();
        if (text->len >= (uint32_t)i && text->ptr) {
            FreezeTextForWrite(text);
            element = (uint8_t *)text->ptr + i;
        }
        Byte(element);
    }
    return length;
}

/* 0x589A70 (thiscall, one argument: the byte p; ret 4; returns p): eight steps of the keystream generator on the first
 * register w[0] only, with the taps w[3], w[6] and w[9] (the same update rule as the first register in Byte, 0x589600).
 * The output bit of a step is the low bit of w[0] before the step; the bits are collected most significant first and xored
 * into *p. The name is a guess from its body (no caller in the exe). */
uint8_t *CBlockCipher::XorFirstRegisterByte(uint8_t *p)
{
    uint8_t out = 0;
    for (int step = 0; step < 8; step++) {
        const uint32_t a = w[0];
        uint32_t bit;
        if (a & 1) {
            w[0] = ((w[3] ^ a) >> 1) | w[9];
            bit  = 1;
        } else {
            w[0] = (a >> 1) & w[6];
            bit  = 0;
        }
        out = (uint8_t)((out << 1) | bit);
    }
    *p ^= out;
    return p;
}

/* hook entry points: qualified calls with `this` in ECX (see Cipher.hpp, declared in namespace io) */
int32_t CC_THISCALL S4R_CBlockCipher_XorStringWithKey(CBlockCipher *self, const MsvcString *key, MsvcString *text)
{
    const int32_t length = self->XorStringWithKey(key, text);
    S4R_NO_TAIL_JUMP();
    return length;
}

uint8_t *CC_THISCALL S4R_CBlockCipher_XorFirstRegisterByte(CBlockCipher *self, uint8_t *p)
{
    uint8_t *result = self->XorFirstRegisterByte(p);
    S4R_NO_TAIL_JUMP();
    return result;
}

}

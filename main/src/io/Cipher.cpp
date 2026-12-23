/**
 * @file Cipher.cpp
 * @brief io (class CBlockCipher, BaseLib)
 * @details
 *   the keystream cipher as the class CBlockCipher: the constructor (0x589290) sets the state, Byte (0x589600) xors the next keystream byte into a buffer; DecryptWithKey sets it up with a key string and runs it over a buffer. MapDecrypt (0x4E98C0) is called by the loaders 0x4E95C3 / 0x4E980A on a 16-byte config value at 0x7B8D10 (read from MISCDATA2 Data04 / Data01), not on the map file. ArchiveDecrypt (0x59E910, key "01234567890123456789") is called only for encrypted archive and packed records (from 0x59CEFE, 0x59DCDF, and the packed driver 0x59DD00); the hook was at 0x59E930, a call inside that function, until the decoder test found it (see the decoder row). The key setup (0x589340) is SetKey; its EH frame (unwinding of the temporary string) is not reproduced. Checked: seed traces of Romans 1 identical with and without the rebuilt cipher (7 of 7 lines). Scripts in game.lib are plain Lua when Lua receives them (captured with a temporary hook on 0x5A75A0): the archive read decodes the packed data first (0x59DB70).
 */

/*
 * Cipher.cpp - the keystream cipher of the game's map and script files (BaseLib), and the decryptions that use it
 */
#include "s4.h"
#include "io/Cipher.hpp"

using io::CBlockCipher;
using msvc6::MsvcString;

namespace io {

/* the string members of MSVCP60 that the key setup calls besides those of msvc6_string.h */
#define CIPHER_Freeze ((void (CC_THISCALL *)(MsvcString *))IAT_PTR(0x005C146C))           /* _Freeze() */
#define CIPHER_Eos    ((void (CC_THISCALL *)(MsvcString *, unsigned))IAT_PTR(0x005C1548)) /* _Eos(n) */
#define CIPHER_Xlen   ((void (CC_CDECL *)(void))IAT_PTR(0x005C1560))                      /* std::_Xlen() */

/* 0x589290 */
CBlockCipher::CBlockCipher()
{
    key.allocator = 0;
    key.ptr = 0;
    key.len = 0;
    key.res = 0;
    static const uint32_t init[12] = {
        0x13579BDF, 0x2468ACE0, 0xFDB97531, 0x80000062, 0x40000020, 0x10000002,
        0x7FFFFFFF, 0x3FFFFFFF, 0x0FFFFFFF, 0x80000000, 0xC0000000, 0xF0000000,
    };
    for (int i = 0; i < 12; i++)
        w[i] = init[i];
}

/* 0x589600: eight bit steps; bit i of the keystream is dl ^ prevBit, the byte is xored into *p.
 * w[0], w[1], w[2] are the three registers; the taps are the other words. */
void CBlockCipher::Byte(uint8_t *p)
{
    uint32_t prevBit = w[1] & 1;
    uint32_t dl      = w[2] & 1;
    uint8_t  out     = 0;
    for (int k = 0; k < 8; k++) {
        uint32_t a = w[0];
        if (a & 1) {
            w[0] = ((w[3] ^ a) >> 1) | w[9];
            uint32_t b = w[1];
            if (b & 1) {
                w[1] = ((w[4] ^ b) >> 1) | w[10];
                prevBit = 1;
            } else {
                w[1] = (b >> 1) & w[7];
                prevBit = 0;
            }
        } else {
            w[0] = (a >> 1) & w[6];
            uint32_t cc = w[2];
            if (cc & 1) {
                w[2] = ((w[5] ^ cc) >> 1) | w[11];
                dl = 1;
            } else {
                w[2] = (cc >> 1) & w[8];
                dl = 0;
            }
        }
        out = (uint8_t)((out << 1) | (dl ^ prevBit));
    }
    *p ^= out;
}

/* 0x589340: the key is kept in `key`; a copy of it (or "Default Seed" when it is empty) is padded to 12 characters
 * by appending its own characters from the start, and the characters i, i + 4 and i + 8 (i = 0..3, sign extended)
 * are shifted into w[0], w[1] and w[2]. A register that ends up 0 gets its initial value. */
void CBlockCipher::SetKey(const MsvcString *keyText)
{
    key.Assign(*keyText);

    MsvcString seed;
    seed.allocator = key.allocator;
    MSVCP60_Tidy(&seed, false);
    seed.Assign(key);

    if (seed.len == 0) {
        static const char defaultSeed[] = "Default Seed";
        const unsigned n = sizeof(defaultSeed) - 1;
        if (MSVCP60_Grow(&seed, n, true)) {
            __builtin_memcpy(seed.ptr, defaultSeed, n);
            seed.len    = n;
            seed.ptr[n] = 0;
        }
    }

    /* operator[] of the string as inlined: the buffer is made unshared and marked frozen */
    auto freeze = [&seed]() {
        if (seed.ptr) {
            uint8_t count = (uint8_t)seed.ptr[-1];
            if (count != 0 && count != 0xFF)
                MSVCP60_Grow(&seed, seed.len, false);
        }
        if (seed.ptr)
            seed.ptr[-1] = (char)0xFF;
    };

    for (unsigned i = 0; seed.len < 12; i++) {
        const char *s = MsvcString_Nullstr;
        if (seed.len >= i && seed.ptr) {
            freeze();
            s = seed.ptr + i;
        }
        char c = *s;
        if (MSVCP60_npos - seed.len <= 1)
            CIPHER_Xlen();
        unsigned n = seed.len + 1;
        if (MSVCP60_Grow(&seed, n, false)) {
            seed.ptr[seed.len] = c;
            CIPHER_Eos(&seed, n);
        }
    }

    for (int i = 8; i - 8 < 4; i++) {
        const char *s = MsvcString_Nullstr;
        w[0] <<= 8;
        if (seed.len >= (unsigned)(i - 8) && seed.ptr) {
            freeze();
            s = seed.ptr + (i - 8);
        }
        w[0] |= (uint32_t)(int32_t)(signed char)*s;

        s = MsvcString_Nullstr;
        w[1] <<= 8;
        if (seed.len >= (unsigned)(i - 4) && seed.ptr) {
            CIPHER_Freeze(&seed);
            s = seed.ptr + (i - 4);
        }
        w[1] |= (uint32_t)(int32_t)(signed char)*s;

        s = MsvcString_Nullstr;
        w[2] <<= 8;
        if (seed.len >= (unsigned)i && seed.ptr) {
            CIPHER_Freeze(&seed);
            s = seed.ptr + i;
        }
        w[2] |= (uint32_t)(int32_t)(signed char)*s;
    }

    if (w[0] == 0)
        w[0] = 0x13579BDF;
    if (w[1] == 0)
        w[1] = 0x2468ACE0;
    if (w[2] == 0)
        w[2] = 0xFDB97531;

    seed.Free();
}

/* the data decrypted in place with a key string: the cipher is set up, keyed, and runs over every byte */
void CBlockCipher::DecryptWithKey(const char *keyText, void *data, int len)
{
    CBlockCipher cipher;
    MsvcString text;
    text.Init(keyText);
    cipher.SetKey(&text);
    for (int i = 0; i < len; i++)
        cipher.Byte((uint8_t *)data + i);
    text.Free();
    cipher.key.ReleaseShared(); /* the cipher's destructor, 0x589300 */
}

/* hook entry points: qualified calls with `this` in ECX (see CGameState.hpp) */
CBlockCipher *CC_THISCALL S4R_CBlockCipher_ctor(CBlockCipher *self) { return new (self) CBlockCipher(); }
void CC_THISCALL S4R_CBlockCipher_Byte(CBlockCipher *self, uint8_t *p) { self->Byte(p); }
void CC_THISCALL S4R_CBlockCipher_SetKey(CBlockCipher *self, const MsvcString *keyText)
{
    self->SetKey(keyText);
    S4R_NO_TAIL_JUMP();
}

}

/* 0x4e98c0: the map's key */
void CC_CDECL S4R_MapDecrypt(void *data, int len)
{
    io::CBlockCipher::DecryptWithKey("19283746574839201324", data, len);
}

/* 0x59e910: the archive's key (the archive decryption of the packed records, the driver 0x59dd00 calls it) */
void CC_CDECL S4R_ArchiveDecrypt(void *data, int len)
{
    io::CBlockCipher::DecryptWithKey("01234567890123456789", data, len);
}
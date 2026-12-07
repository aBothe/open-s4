/*
 * Cipher.cpp - the keystream cipher of the game's map and script files (BaseLib)
 */
#include "s4.h"
#include "io/Cipher.hpp"
#include "s4.h"

namespace io {

/* 0x589290 */
void CC_THISCALL S4R_CipherInit(CBlockCipher *c)
{
    c->flag = 0;
    c->zero[0] = c->zero[1] = c->zero[2] = 0;
    static const uint32_t init[12] = {
        0x13579BDF, 0x2468ACE0, 0xFDB97531, 0x80000062, 0x40000020, 0x10000002,
        0x7FFFFFFF, 0x3FFFFFFF, 0x0FFFFFFF, 0x80000000, 0xC0000000, 0xF0000000,
    };
    for (int i = 0; i < 12; i++)
        c->w[i] = init[i];
}

/* 0x589600: eight bit steps; bit i of the keystream is dl ^ prevBit, the byte is xored into *p.
 * w[0], w[1], w[2] are the three registers; the taps are the other words. */
void CC_THISCALL S4R_CipherByte(CBlockCipher *c, uint8_t *p)
{
    uint32_t *w = c->w;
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
/* the key setup of the cipher (0x589340, the key of a string): kept original, see the README */
#define FUN_00589340_CipherSetKey ((void (CC_THISCALL *)(CBlockCipher *, const MsvcString *))0x00589340)

/* 0x4e98c0 */
void CC_CDECL S4R_MapDecrypt(void *data, int len)
{
    static const char kMapKey[] = "19283746574839201324";
    CBlockCipher cipher;
    S4R_CipherInit(&cipher);
    MsvcString key;
    key.Init(kMapKey);
    FUN_00589340_CipherSetKey(&cipher, &key);
    for (int i = 0; i < len; i++)
        S4R_CipherByte(&cipher, (uint8_t *)data + i);
    key.Free();
}

}
/* io/Cipher.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CIPHER_HPP
#define S4R_CIPHER_HPP

#include "msvc6.h"

/* the keystream cipher of the game's map and script files (0x589290 init, 0x589600 one byte; the key of the map
 * decryption at 0x4E98C0 is the table "19283746574839201324" there). 0x40 bytes; the words at +0x10 are the state. */
namespace io {
struct CBlockCipher {
    uint8_t  flag;      /* +0x00: not read by the cipher */
    uint8_t  pad[3];
    uint32_t zero[3];   /* +0x04..+0x0C */
    uint32_t w[12];     /* +0x10..+0x3C */
};

/* 0x589290: the state of a new cipher */
void CC_THISCALL S4R_CipherInit(CBlockCipher *c);
/* 0x589600: XORs the next keystream byte into *p */
void CC_THISCALL S4R_CipherByte(CBlockCipher *c, uint8_t *p);
/* 0x4e98c0: decrypts a map's or script's data in place with the map key; the key setup (0x589340) stays original */
void CC_CDECL S4R_MapDecrypt(void *data, int len);
}

#endif
/* io/Cipher.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CIPHER_HPP
#define S4R_CIPHER_HPP

#include "msvc6.h"

/* the keystream cipher of the game's map and script files (BaseLib). The state is the words at +0x10; the object
 * is 0x40 bytes (the first 16 bytes are the std::string the key is stored in by the key setup, 0x589340). */
namespace io {
class CBlockCipher {
public:
    CBlockCipher();                                       /* 0x589290 */
    void Byte(uint8_t *p);                                /* 0x589600: the next keystream byte is xored into *p */
    static void DecryptWithKey(const char *key, void *data, int len); /* set up, key, and run over the data */

    uint8_t  flag;        /* +0x00: the allocator byte of the key string; not read by the cipher */
    uint8_t  pad[3];
    uint32_t zero[3];     /* +0x04..+0x0C: the key string's pointer, length and reserve */
    uint32_t w[12];       /* +0x10..+0x3C: the state */
};

/* the hook entry points of the members (qualified, with `this` in ECX) */
io::CBlockCipher *CC_THISCALL S4R_CBlockCipher_ctor(io::CBlockCipher *self);
void CC_THISCALL S4R_CBlockCipher_Byte(io::CBlockCipher *self, uint8_t *p);
}

/* 0x4e98c0: the map's data decrypted in place with the map key */
void CC_CDECL S4R_MapDecrypt(void *data, int len);
/* 0x59e910: the same with the archive's key */
void CC_CDECL S4R_ArchiveDecrypt(void *data, int len);

#endif
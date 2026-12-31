/* io/Cipher.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CIPHER_HPP
#define S4R_CIPHER_HPP

#include "msvc6.h"
#include "msvc6_string.h"

/* the keystream cipher of the game's map and script files (BaseLib). The state is the words at +0x10; the object
 * is 0x40 bytes (the first 16 bytes are the std::string the key is stored in by the key setup, 0x589340). */
namespace io {
class CBlockCipher {
public:
    CBlockCipher();                                       /* 0x589290 */
    void Byte(uint8_t *p);                                /* 0x589600: the next keystream byte is xored into *p */
    /* 0x589340 (thiscall, one argument; ret 4): keeps a copy of the key string and mixes it into w[0..2] */
    void SetKey(const msvc6::MsvcString *keyText);
    static void DecryptWithKey(const char *key, void *data, int len); /* set up, key, and run over the data */
    int32_t XorStringWithKey(const msvc6::MsvcString *key, msvc6::MsvcString *text); /* 0x5899A0: SetKey(key), then xors every byte of text in place; ret 8; returns the length */
    uint8_t *XorFirstRegisterByte(uint8_t *p); /* 0x589A70: xors the keystream byte of the first register w[0] into *p; ret 4; returns p */
    /* 0x5896D0 (thiscall, two stack arguments: keyText, path; ret 8; no result): the file at path (MsvcString, opened r+b)
       is decrypted in place with the key; unreferenced in S4_Main.exe */
    void DecryptFileWithKey(const msvc6::MsvcString *keyText, const msvc6::MsvcString *path);

    msvc6::MsvcString key; /* +0x00: the key string (released by the owner, the original's destructor 0x589300) */
    uint32_t w[12];       /* +0x10..+0x3C: the state */
};

/* the hook entry points of the members (qualified, with `this` in ECX) */
io::CBlockCipher *CC_THISCALL S4R_CBlockCipher_ctor(io::CBlockCipher *self);
void CC_THISCALL S4R_CBlockCipher_Byte(io::CBlockCipher *self, uint8_t *p);
void CC_THISCALL S4R_CBlockCipher_SetKey(io::CBlockCipher *self, const msvc6::MsvcString *keyText);
int32_t CC_THISCALL S4R_CBlockCipher_XorStringWithKey(io::CBlockCipher *self, const msvc6::MsvcString *key, msvc6::MsvcString *text); /* 0x5899A0 */
uint8_t *CC_THISCALL S4R_CBlockCipher_XorFirstRegisterByte(io::CBlockCipher *self, uint8_t *p); /* 0x589A70 */
void CC_THISCALL S4R_CBlockCipher_DecryptFileWithKey(io::CBlockCipher *self, const msvc6::MsvcString *keyText, const msvc6::MsvcString *path); /* 0x5896D0 */
}

/* 0x4e98c0: the map's data decrypted in place with the map key */
void CC_CDECL S4R_MapDecrypt(void *data, int len);
/* 0x59e910: the same with the archive's key */
void CC_CDECL S4R_ArchiveDecrypt(void *data, int len);

#endif
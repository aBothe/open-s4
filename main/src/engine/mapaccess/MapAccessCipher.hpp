/*
 * MapAccessCipher.hpp - the two string and file members of MapAccess.dll's own BaseLib copy of the keystream cipher
 * (CBlockCipher, the same layout as io::CBlockCipher: the key string at +0, the registers w[] at +0x10). The names are
 * those of the game's twins in io/Cipher.hpp; they are guesses from the twins and from the bodies in the listing.
 * Their SetKey (0x19C031E0) and Byte (0x19C034A0) are called at the DLL's own entries. The byte cipher of the first register
 * (0x19C03910) is io::CBlockCipher::XorFirstRegisterByte and has no entry here.
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPACCESSCIPHER_HPP
#define S4R_ENGINE_MAPACCESS_MAPACCESSCIPHER_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "io/Cipher.hpp"

namespace engine {
namespace mapaccess {

/* 0x19C03570 (thiscall, two stack arguments: keyText, path; ret 8; no result): the file at path is decrypted in place */
void CC_THISCALL S4R_MapAccessCipher_DecryptFileWithKey(io::CBlockCipher *self, const msvc6::MsvcString *keyText, const msvc6::MsvcString *path);
/* 0x19C03840 (thiscall, two stack arguments: key, text; ret 8; returns the text length in eax): the text is xored in place */
int32_t CC_THISCALL S4R_MapAccessCipher_XorStringWithKey(io::CBlockCipher *self, const msvc6::MsvcString *key, msvc6::MsvcString *text);

} /* namespace mapaccess */
} /* namespace engine */

#endif

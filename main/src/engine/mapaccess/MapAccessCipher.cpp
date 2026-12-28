/*
 * MapAccessCipher.cpp - MapAccess.dll's BaseLib copy of the keystream cipher: CBlockCipher::DecryptFileWithKey (0x19C03570)
 * and CBlockCipher::XorStringWithKey (0x19C03840). The bodies follow the listings. SetKey (0x19C031E0) and Byte (0x19C034A0)
 * are called at the DLL's own entries through the aliases below (ported by MapAccess_1, not here).
 *
 * Not reproduced: the MSVCP60 stream objects of 0x19C03570 (ifstream, ostream and filebuf on one file, mode in|out|binary).
 * The file is opened with the C runtime in "r+b" mode, read one byte, decrypted, stepped back and written, as the game's
 * twin does (io/Cipher_DecryptFile.cpp); the unwinding frame of the original is not reproduced either. The copy-on-write
 * step of 0x19C03840 (the inlined operator[]) is reproduced branch by branch from its listing.
 */
#include "msvc6.h"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"
#include "msvc6_string.h"
#include "io/Cipher.hpp"
#include "io/FileCommon.hpp"
#include "engine/mapaccess/MapAccessCipher.hpp"

namespace engine {
namespace mapaccess {

namespace {

/* 0x19C031E0 (thiscall, one argument: the key string; ret 4; no result): SetKey of the DLL's cipher */
typedef void(CC_THISCALL *MapAccessCipherSetKeyFunction)(io::CBlockCipher *self, const msvc6::MsvcString *keyText);
const uintptr_t kMapAccessCipherSetKeyAddress = 0x19C031E0;

/* 0x19C034A0 (thiscall, one argument: the byte pointer; ret 4; no result): Byte of the DLL's cipher */
typedef void(CC_THISCALL *MapAccessCipherByteFunction)(io::CBlockCipher *self, uint8_t *p);
const uintptr_t kMapAccessCipherByteAddress = 0x19C034A0;

void SetKeyOriginal(io::CBlockCipher *self, const msvc6::MsvcString *keyText)
{
    reinterpret_cast<MapAccessCipherSetKeyFunction>(kMapAccessCipherSetKeyAddress)(self, keyText);
}

void ByteOriginal(io::CBlockCipher *self, uint8_t *p)
{
    reinterpret_cast<MapAccessCipherByteFunction>(kMapAccessCipherByteAddress)(self, p);
}

/* The non-const operator[] of MSVC6 that the loop of 0x19C03840 runs before each element (inlined in the original, its
 * branches taken in this order): a buffer whose count byte is 0 or 0xFF is only marked; a shared one (any other count)
 * is copied with _Copy(len) after the length check (_Xlen when len > npos - 2), or, for len 0, released and emptied. The
 * buffer is then marked as frozen (count 0xFF). The loop only calls it with a non-null buffer. */
void FreezeTextForWrite(msvc6::MsvcString *text)
{
    const uint8_t count = (uint8_t)text->ptr[-1];
    if (count != 0 && count != 0xFF) {
        if (text->len > MSVCP60_npos - 2)
            msvcp_xlen();
        if (text->len != 0) {
            msvcp_string_copy_buffer(text, text->len);
        } else {
            text->ptr[-1] = (char)(count - 1);
            text->ptr = 0;
            text->len = 0;
            text->res = 0;
            return;
        }
    }
    if (text->ptr)
        text->ptr[-1] = (char)0xFF;
}

} /* namespace */

/* 0x19C03570 (thiscall, two stack arguments: keyText, path; ret 8; no result). The path is the string's buffer, or the empty
 * string when it has none. The key is set after the open, also when the file does not open (the original sets failbit and
 * the loop then finds nothing). */
void CC_THISCALL S4R_MapAccessCipher_DecryptFileWithKey(io::CBlockCipher *self, const msvc6::MsvcString *keyText, const msvc6::MsvcString *path)
{
    const char *name = path->ptr ? path->ptr : MsvcString_Nullstr;
    io::MsvcFile *file = crt_fopen(name, "r+b");
    SetKeyOriginal(self, keyText);
    if (file) {
        uint8_t byte = 0;
        while (crt_fread(&byte, 1, 1, file) == 1) {
            ByteOriginal(self, &byte);
            crt_fseek(file, -1, 1); /* SEEK_CUR: the decrypted byte is written where it was read */
            crt_fwrite(&byte, 1, 1, file);
        }
        crt_fclose(file);
    }
    S4R_NO_TAIL_JUMP();
}

/* 0x19C03840 (thiscall, two stack arguments: key, text; ret 8; returns the text length in eax). SetKey(key), then every
 * byte of text is xored with the next keystream byte, in place. The length is read once after the key setup; each element
 * is reached through the freezing operator[] (FreezeTextForWrite), or is the empty string past the end. */
int32_t CC_THISCALL S4R_MapAccessCipher_XorStringWithKey(io::CBlockCipher *self, const msvc6::MsvcString *key, msvc6::MsvcString *text)
{
    SetKeyOriginal(self, key);
    const int32_t length = (int32_t)text->len;
    for (int32_t i = 0; i < length; i++) {
        uint8_t *element = (uint8_t *)MsvcString_Nullstr;
        if (text->len >= (uint32_t)i && text->ptr) {
            FreezeTextForWrite(text);
            element = (uint8_t *)text->ptr + i;
        }
        ByteOriginal(self, element);
    }
    S4R_NO_TAIL_JUMP();
    return length;
}

} /* namespace mapaccess */
} /* namespace engine */

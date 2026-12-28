/*
 * Cipher_DecryptFile.cpp - CBlockCipher::DecryptFileWithKey (0x5896D0), a member of CBlockCipher (io/Cipher.hpp).
 *
 * The original opens the file in place (ifstream and ostream on one filebuf, mode in|out|binary, 0x23), sets the key,
 * then loops: peek a byte, decrypt it with Byte, write it back at the same position, read on. The rebuilt member does
 * the same with the C runtime file functions: read one byte, step back, write the decrypted byte. The MSVCP60 stream
 * objects of the original (ios_base, basic_ios, filebuf and their vbtables) are not rebuilt; their effect here is the
 * position and the write.
 *
 * Not rebuilt: the unwinding frame of the original (its FuncInfo 0x61C468 has no try block, only the cleanup of
 * its temporaries; the rebuilt code frees them on the normal path only). Unreferenced in S4_Main.exe: no direct call
 * and no pointer (the hook is assumed unused).
 */
#include "s4.h"
#include "io/Cipher.hpp"
#include "io/FileCommon.hpp"
#include "msvc6_crt.h"

using io::CBlockCipher;
using msvc6::MsvcString;

namespace io {

/* 0x5896D0 (thiscall, two stack arguments: the key string, the path string; ret 8; no result).
 * The path is the string's buffer, or the empty string when it has none; a file that does not open is left alone
 * (the original sets failbit and the loop finds nothing to read). */
void CBlockCipher::DecryptFileWithKey(const MsvcString *keyText, const MsvcString *path)
{
    const char *name = path->ptr ? path->ptr : MsvcString_Nullstr;
    io::MsvcFile *file = crt_fopen(name, "r+b");
    SetKey(keyText);
    if (!file)
        return;
    uint8_t byte = 0;
    while (crt_fread(&byte, 1, 1, file) == 1) {
        Byte(&byte);
        crt_fseek(file, -1, 1); /* SEEK_CUR: the byte is written where it was read */
        crt_fwrite(&byte, 1, 1, file);
    }
    crt_fclose(file);
}

/* hook entry point: the qualified member with `this` in ECX (see Cipher.hpp) */
void CC_THISCALL S4R_CBlockCipher_DecryptFileWithKey(CBlockCipher *self, const MsvcString *keyText, const MsvcString *path)
{
    self->DecryptFileWithKey(keyText, path);
    S4R_NO_TAIL_JUMP();
}

}

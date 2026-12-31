/* Symbols a shared source names in a function the editor does not hook. Reaching one is a bug. */
#include "io/Cipher.hpp"

/* named by S4R_PackedDecodeDriver (io\PackedDecoder.cpp) */
void CC_CDECL S4R_ArchiveDecrypt(void *, int)
{
    __builtin_trap();
}

/* referenced by every object with floating point; the MinGW runtime the DLL links does not define it */
extern "C" int _fltused = 0;

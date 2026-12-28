/* game/TableNameComparators_Sweep6.cpp - see TableNameComparators_Sweep6.hpp. Each function is the original's
   stricmp call with the names read through one pointer level; the listings are the originals. */
#include "game/TableNameComparators_Sweep6.hpp"
#include "msvc6_crt.h"

namespace game {
namespace tables {

/* 0x59BDA0 (cdecl; plain ret; returns eax):
   mov eax,[esp+8]; mov edx,[esp+4]; mov ecx,[eax]; push ecx; push edx; call _stricmp; add esp,8; ret */
int CC_CDECL S4R_CompareKeyWithElementName_59BDA0(const char *key, const void *element)
{
    return crt_stricmp(key, *static_cast<const char *const *>(element));
}

/* 0x59BDC0 (cdecl; plain ret; returns eax): the same instructions as 0x59BDA0 */
int CC_CDECL S4R_CompareKeyWithElementName_59BDC0(const char *key, const void *element)
{
    return crt_stricmp(key, *static_cast<const char *const *>(element));
}

/* 0x59BDE0 (cdecl; plain ret; returns eax):
   mov eax,[esp+8]; mov edx,[esp+4]; mov ecx,[eax]; mov eax,[edx]; push ecx; push eax; call _stricmp; add esp,8; ret */
int CC_CDECL S4R_CompareElementNames_59BDE0(const void *first, const void *second)
{
    return crt_stricmp(*static_cast<const char *const *>(first), *static_cast<const char *const *>(second));
}

/* 0x59BE00 (cdecl; plain ret; returns eax): the same instructions as 0x59BDE0 */
int CC_CDECL S4R_CompareElementNames_59BE00(const void *first, const void *second)
{
    return crt_stricmp(*static_cast<const char *const *>(first), *static_cast<const char *const *>(second));
}

} // namespace tables
} // namespace game

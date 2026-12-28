/* game/TableNameComparators_Sweep6.hpp - the four cdecl comparators that the game passes to bsearch (its name tables
   are searched with case-insensitive string keys). Their owners are not known, so they are free functions in
   namespace game::tables. Two pairs have identical bodies: they are separate instantiations in the original. */
#ifndef S4R_TABLENAMECOMPARATORS_SWEEP6_HPP
#define S4R_TABLENAMECOMPARATORS_SWEEP6_HPP

#include "msvc6.h"

namespace game {
namespace tables {

/* 0x59BDA0 (cdecl; two stack arguments: the key string, the element; plain ret; returns the stricmp result in eax) */
int CC_CDECL S4R_CompareKeyWithElementName_59BDA0(const char *key, const void *element);

/* 0x59BDC0 (cdecl; same body as 0x59BDA0; plain ret; returns eax) */
int CC_CDECL S4R_CompareKeyWithElementName_59BDC0(const char *key, const void *element);

/* 0x59BDE0 (cdecl; two stack arguments: two element pointers whose first field is a name string; plain ret; returns eax) */
int CC_CDECL S4R_CompareElementNames_59BDE0(const void *first, const void *second);

/* 0x59BE00 (cdecl; same body as 0x59BDE0; plain ret; returns eax) */
int CC_CDECL S4R_CompareElementNames_59BE00(const void *first, const void *second);

} // namespace tables
} // namespace game

#endif

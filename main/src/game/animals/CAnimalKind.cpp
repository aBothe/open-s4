/*
 * CAnimalKind.cpp - the kind table of the animals (CAnimalKind.hpp): 0x415300, 0x4152E0 and the name lookup 0x4F31C0.
 */
#include "s4.h"
#include "game/animals/CAnimalKind.hpp"

namespace game {
namespace animals {

#define ANIMAL_KINDS ((AnimalKind *)0x0068C9A0)
#define KIND_NAMES   ((const char **)0x005F271C) /* name pointers, eight bytes apart (two dwords per entry) */

/* 0x415300 (stdcall, one argument) */
AnimalKind *FindKind(int index)
{
    if (index < 0 || index > 0x11)
        return 0;
    return &ANIMAL_KINDS[index];
}

/* 0x4152E0 (stdcall, one argument) */
uint8_t KindFlag(int index)
{
    AnimalKind *kind = FindKind(index);
    if (kind == 0)
        return 0;
    return kind->huntable;
}

/* 0x4F31C0 (cdecl, one argument) */
const char *KindName(int index)
{
    if ((unsigned)index >= 0x12)
        return "<INVALID>";
    return KIND_NAMES[index * 2];
}

}
}

/* the hook entries */
game::animals::AnimalKind *CC_STDCALL S4R_FindKind(int index) { return game::animals::FindKind(index); }
uint8_t CC_STDCALL S4R_KindFlag(int index) { return game::animals::KindFlag(index); }
const char *CC_CDECL S4R_KindName(int index) { return game::animals::KindName(index); }

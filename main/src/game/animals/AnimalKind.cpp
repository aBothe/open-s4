/**
 * @file AnimalKind.cpp
 * @brief animal kinds and effects (guess: 0x28-byte entries, kinds at 0x68C9A0, effects at 0x68CC78)
 * @details
 *   0x415300 (`FindKind`), 0x4152E0 (`KindFlag`: the HUNTABLE byte) and the name lookup 0x4F31C0 (`KindName`, the section of a kind or effect). Checked: 1228 neighbour tests in a Romans 1 run, identical traces; the loader fills these entries (see the next row).
 */

/*
 * AnimalKind.cpp - the kind table of the animals (AnimalKind.hpp): 0x415300, 0x4152E0 and the name lookup 0x4F31C0.
 */
#include "s4.h"
#include "game/animals/AnimalKind.hpp"

namespace game {
namespace animals {

#define ANIMAL_KINDS ((AnimalKind *)0x0068C9A0)
#define ANIMAL_EFFECTS ((AnimalKind *)0x0068CC78)
#define KIND_NAMES   ((const char **)0x005F271C) /* name pointers, eight bytes apart (two dwords per entry) */

/* 0x415300 (stdcall, one argument) */
AnimalKind *FindKind(int index)
{
    if (index < 0 || index > 0x11)
        return 0;
    return &ANIMAL_KINDS[index];
}

/* 0x415320 (stdcall, one argument): the effects are eight entries of the same size, from 0x68CC78 */
AnimalKind *FindEffect(int index)
{
    if (index < 0 || index >= 8)
        return 0;
    return &ANIMAL_EFFECTS[index];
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
game::animals::AnimalKind *CC_STDCALL S4R_FindEffect(int index) { return game::animals::FindEffect(index); }
uint8_t CC_STDCALL S4R_KindFlag(int index) { return game::animals::KindFlag(index); }
const char *CC_CDECL S4R_KindName(int index) { return game::animals::KindName(index); }

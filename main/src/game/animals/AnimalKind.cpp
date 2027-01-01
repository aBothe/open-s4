/**
 * @file AnimalKind.cpp
 * @brief animal kinds and effects (guess: 0x28-byte entries, kinds at 0x68C9A0, effects at 0x68CC78)
 * @details
 *   0x415300 (`FindKind`), 0x4152E0 (`KindFlag`: the HUNTABLE byte) and the name lookup 0x4F31C0 (`KindName`, the section of a kind or effect). Checked: 1228 neighbour tests in a Romans 1 run, identical traces; the loader fills these entries (see the next row).
 */

/*
 * AnimalKind.cpp - the kind table of the animals (AnimalKind.hpp): 0x415300, 0x4152E0 and the name lookup 0x4F31C0.
 */
#include "msvc6.h"
#include "game/animals/AnimalKind.hpp"

namespace game {
namespace animals {

namespace {
/* 0x5F271C of the original */
constexpr const char *kKindNames[18] = {
    "ANIMAL_NO_ANIMAL", "ANIMAL_BOAR", "ANIMAL_DARKBUG", "ANIMAL_DARKBUGBIG",
    "ANIMAL_DEERFE", "ANIMAL_DEERMA", "ANIMAL_FOX", "ANIMAL_CHICKEN",
    "ANIMAL_JAGUAR", "ANIMAL_RABBIT", "ANIMAL_DOLPHIN", "ANIMAL_NESSY",
    "ANIMAL_SHARK", "ANIMAL_WILDBEAR", "ANIMAL_WOLF", "ANIMAL_FISH",
    "ANIMAL_RABBIT2", "ANIMAL_BULL",
};
}

/* 0x415300 (stdcall, one argument) */
AnimalKind *FindKind(int index)
{
    if (index < 0 || index > 0x11)
        return 0;
    return &AnimalKind::Kinds()[index];
}

/* 0x415320 (stdcall, one argument): the effects are eight entries of the same size, from 0x68CC78 */
AnimalKind *FindEffect(int index)
{
    if (index < 0 || index >= 8)
        return 0;
    return &AnimalKind::Effects()[index];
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
    return kKindNames[index];
}

}
}

/* the hook entries */
game::animals::AnimalKind *CC_STDCALL S4R_FindKind(int index) { return game::animals::FindKind(index); }
game::animals::AnimalKind *CC_STDCALL S4R_FindEffect(int index) { return game::animals::FindEffect(index); }
uint8_t CC_STDCALL S4R_KindFlag(int index) { return game::animals::KindFlag(index); }
const char *CC_CDECL S4R_KindName(int index) { return game::animals::KindName(index); }

/*
 * SaveAnimals.cpp - the animals chunk of a save game: 0x414EA0 (thiscall: the animal list's manager at ECX, the
 * chunk file as the argument). The entries with the flag 0x80 are written as text (ObjectText.cpp), as chunk 0xA5.
 * The animals' own Save functions are the animal class's (still original).
 */
#include "s4.h"
#include "io/CMapFile.hpp"
#include "game/savegame/ObjectText.hpp"

static bool MatchAnimal(uint8_t flag)
{
    return flag == 0x80;
}

/* 0x414EA0 */
void CC_THISCALL S4R_Animals_Save(void *self, io::CMapFile *f)
{
    (void)self;
    game::savegame::WriteObjectText(f, 0xA5, MatchAnimal, false);
}

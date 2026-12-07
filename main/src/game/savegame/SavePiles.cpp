/*
 * SavePiles.cpp - the piles chunk of a save game: 0x41AD60 (thiscall: the manager at ECX, the chunk file as the
 * argument). The entries with the flag 0x10 are written as text (ObjectText.cpp), as chunk 0xA3; the exception
 * mask of the stream is restored at the end (the original's EBX & 7, read at the start).
 */
#include "s4.h"
#include "io/CMapFile.hpp"
#include "game/savegame/ObjectText.hpp"

static bool MatchPile(uint8_t flag)
{
    return flag == 0x10;
}

/* 0x41AD60 */
void CC_THISCALL S4R_Piles_Save(void *self, io::CMapFile *f)
{
    (void)self;
    game::savegame::WriteObjectText(f, 0xA3, MatchPile, true);
}

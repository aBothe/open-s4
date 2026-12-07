/*
 * SaveVehicles.cpp - the vehicles chunk of a save game: 0x46B7A0 (thiscall: the manager at ECX, the chunk file as
 * the argument). The entries with the flag 0x02 or 0x04 are written as text (ObjectText.cpp), as chunk 0xA6; the
 * exception mask of the stream is restored at the end (the original's EBX & 7, read at the start). The vehicles'
 * own Save functions are the vehicle class's (still original).
 */
#include "s4.h"
#include "io/CMapFile.hpp"
#include "game/savegame/ObjectText.hpp"

static bool MatchVehicle(uint8_t flag)
{
    return flag == 0x02 || flag == 0x04;
}

/* 0x46B7A0 */
void CC_THISCALL S4R_Vehicles_Save(void *self, io::CMapFile *f)
{
    (void)self;
    game::savegame::WriteObjectText(f, 0xA6, MatchVehicle, true);
}

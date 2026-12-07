/*
 * SaveGameWriter.cpp - the game's side of a save's chunk file (see SaveGameWriter.hpp). The chunk writers are in
 * io/CMapFile_Chunks.cpp; the parts are in their own files (CGameChunkGeneral.cpp, SaveAnimals.cpp, ...), and
 * the free functions below are the hook entry points of the original's section and object writers and of the
 * CURRENT and WORLD parts.
 */
#include "s4.h"
#include "game/savegame/SaveGameWriter.hpp"

namespace game {
namespace savegame {

#define FUN_0055e400_SetProgress     ((void (CC_CDECL *)(int))0x0055E400)

/* 0x4E5C50: a section of the save: the name is traced, the section header is written when there is a name
 * (the second name, when given, is the one written), and the progress bar moves one step. The progress is
 * the step count times 100 over the total, clamped to the total (the count is signed: below 0 it is 0). */
void SaveGameWriter::WriteSection(const char *name, const char *alt)
{
    const char *s = alt ? alt : name;
    if (name)
        BBSupportTracePrintF(1, "%s", name);
    if (s)
        file_->WriteHeader(s);
    if (GAME_VAR(int, 0x006548CC) < 1)
        GAME_VAR(int, 0x006548CC) = 1;
    GAME_VAR(int, 0x007B8B60) = GAME_VAR(int, 0x007B8B60) + 1;
    if (GAME_VAR(int, 0x007B8B60) < 0)
        GAME_VAR(int, 0x007B8B60) = 0;
    else if (GAME_VAR(int, 0x006548CC) < GAME_VAR(int, 0x007B8B60))
        GAME_VAR(int, 0x007B8B60) = GAME_VAR(int, 0x006548CC);
    FUN_0055e400_SetProgress((GAME_VAR(int, 0x007B8B60) * 100) / GAME_VAR(int, 0x006548CC));
}

/* 0x4E5CD0: a persistent object: its section, then its chunk with the id */
void SaveGameWriter::WriteObject(unsigned id, unsigned a, void *obj, const char *name, const char *alt)
{
    WriteSection(name, alt);
    file_->WriteObjectChunk(id, a, obj, 0);
}

/* 0x4E7270: the CURRENT part: the object at +0xB0 of the object at 0xA32A04 (its data at +0x18, null when there
 * is none), chunk 0x84 */
bool SaveGameWriter::SaveCurrent()
{
    char *p = GAME_VAR(char *, 0x00A32A04);
    char *q = *(char **)(p + 0xB0);
    file_->WriteObjectChunk(0x84, 0, q ? q + 0x18 : 0, 0);
    return true;
}

/* 0x4025C0: the WORLD part. The map's cells (size * size) get a flag buffer: the low nibble of a table entry
 * (0x9040F8, 20 bytes per entry) picked by a word of the list at 0x681DFC for each of the list's entries (the
 * rest stays zero). Then the chunks: the flags (0xD2), and the arrays at 0x6829A0 (dwords per cell, chunk 0xC8),
 * 0x681CF0 (bytes, 0xCD), 0x681E08 (words, 0xCA), 0x6829A4 (words, 0xC9), 0x681E0C (bytes, 0xCF), 0x681E04
 * (bytes, 0xD1); a null array is skipped. The object at 0x681CEC writes its part last (its Save with the file and
 * the chunk id 0xCC, a thiscall). The original's cleanup frame frees the flag buffer when an exception passes
 * through; this rebuild does not, so it leaks on a failed write (as WriteObjectChunk does). */
bool SaveGameWriter::SaveWorld()
{
    unsigned size  = GAME_VAR(unsigned, 0x006829A8);
    unsigned cells = size * size;
    unsigned char *flags = (unsigned char *)game_new(cells);
    memset(flags, 0, cells);
    int count = GAME_VAR(int, 0x006829AC);
    const unsigned short *list = GAME_VAR(const unsigned short *, 0x00681DFC);
    const unsigned char *table = (const unsigned char *)0x009040F8;
    for (int i = 0; i < count; i++)
        flags[i] = table[list[i] * 20] & 0xF;
    if (flags)
        file_->WriteChunk(0xD2, 0, cells, flags, 0);
    if (flags)
        game_delete(flags);

    void *arr;
    if ((arr = GAME_VAR(void *, 0x006829A0)) != 0)
        file_->WriteChunk(0xC8, 0, cells * 4, arr, 0);
    if ((arr = GAME_VAR(void *, 0x00681CF0)) != 0)
        file_->WriteChunk(0xCD, 0, cells, arr, 0);
    if ((arr = GAME_VAR(void *, 0x00681E08)) != 0)
        file_->WriteChunk(0xCA, 0, cells * 2, arr, 0);
    if ((arr = GAME_VAR(void *, 0x006829A4)) != 0)
        file_->WriteChunk(0xC9, 0, cells * 2, arr, 0);
    if ((arr = GAME_VAR(void *, 0x00681E0C)) != 0)
        file_->WriteChunk(0xCF, 0, cells, arr, 0);
    if ((arr = GAME_VAR(void *, 0x00681E04)) != 0)
        file_->WriteChunk(0xD1, 0, cells, arr, 0);

    void *obj = GAME_VAR(void *, 0x00681CEC);
    ((void (CC_THISCALL *)(void *, io::CMapFile *, unsigned))VFUNC(obj, 1))(obj, file_, 0xCC);
    return true;
}

void SaveGameWriter::SaveGeneral()
{
    S4R_SaveGeneral(file_);
}

void SaveGameWriter::SaveAnimals(void *manager)
{
    S4R_Animals_Save(manager, file_);
}

void SaveGameWriter::SavePiles(void *manager)
{
    S4R_Piles_Save(manager, file_);
}

void SaveGameWriter::SaveVehicles(void *manager)
{
    S4R_Vehicles_Save(manager, file_);
}

void SaveGameWriter::SaveDecoObjects(void *manager)
{
    S4R_DecoObjects_Save(manager, file_);
}

void SaveGameWriter::SaveSettlers(void *manager)
{
    S4R_Settlers_Save(manager, file_);
}

void SaveGameWriter::SaveFlyingEntities(void *manager)
{
    S4R_FlyingEntities_Save(manager, file_);
}

void SaveGameWriter::SaveBuildings(void *manager)
{
    S4R_Buildings_Save(manager, file_);
}

void SaveGameWriter::SaveMapObjects(void *manager)
{
    S4R_MapObjects_Save(manager, file_);
}

void SaveGameWriter::SaveEcoSectors(void *manager)
{
    S4R_EcoSectors_Save(manager, file_);
}

}
}

/* hook entry points: the original's section and object writers and the CURRENT and WORLD parts */
void CC_CDECL S4R_WriteSection(io::CMapFile *f, const char *name, const char *alt)
{
    game::savegame::SaveGameWriter(f).WriteSection(name, alt);
}

void CC_CDECL S4R_WriteObject(io::CMapFile *f, unsigned id, unsigned a, void *obj, const char *name, const char *alt)
{
    game::savegame::SaveGameWriter(f).WriteObject(id, a, obj, name, alt);
}

bool CC_CDECL S4R_SaveCurrent(io::CMapFile *f)
{
    return game::savegame::SaveGameWriter(f).SaveCurrent();
}

bool CC_CDECL S4R_SaveWorld(io::CMapFile *f)
{
    return game::savegame::SaveGameWriter(f).SaveWorld();
}

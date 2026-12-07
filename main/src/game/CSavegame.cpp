/*
 * CSavegame.cpp - writing a save game: 0x4E5D10
 *
 * Called by CStateGame::HandleEvent (CStateGame_Input.cpp, events 0x29 / 0xFA8) with the file name. The save
 * file is a chunk file (the BaseLib class at 0x403810, 0x480 bytes on the stack): a named section
 * (S4R_WriteSection, 0x4E5C50) or a persistent object with a chunk id (S4R_WriteObject, 0x4E5CD0) for each
 * part of the game. These two and their chunk writers (io/CMapFile_Chunks.cpp) are rebuilt, and so are the
 * CURRENT and WORLD parts (S4R_SaveCurrent, S4R_SaveWorld). The other parts write their data themselves
 * (still original), and so does the chunk record writer 0x404AF0. The order of the chunks is the file format.
 *
 * The original wraps the writing in try { } catch (CBBFileException&) { } catch (CS4InvalidMapException&)
 * { }: both trace a message and make the result false. They are emulated with two nested SEH catch
 * frames (msvc6.h, CATCH_TYPE_TRY); the objects the original destroys while unwinding (the chunk file
 * and the traders' list) are destroyed by hand before the catch body, in the same order.
 */
#include "s4.h"

/* the parts that write themselves */
#define FUN_004a0140_EcoSectors_Save ((void (CC_THISCALL *)(void *, void *))0x004A0140)
#define FUN_00475610_MapObjects_Save ((void (CC_THISCALL *)(void *, void *))0x00475610)
#define FUN_0040e120_DecoObjects_Save ((void (CC_THISCALL *)(void *, void *))0x0040E120)
#define FUN_0041ad60_Piles_Save      ((void (CC_THISCALL *)(void *, void *))0x0041AD60)
#define FUN_00423f30_Buildings_Save  ((void (CC_THISCALL *)(void *, void *))0x00423F30)
#define FUN_00454b30_Settlers_Save   ((void (CC_THISCALL *)(void *, void *))0x00454B30)
#define FUN_0046b7a0_Vehicles_Save   ((void (CC_THISCALL *)(void *, void *))0x0046B7A0)
#define FUN_0046ee00_Flying_Save     ((void (CC_THISCALL *)(void *, void *))0x0046EE00)
#define FUN_00414ea0_Animals_Save    ((void (CC_THISCALL *)(void *, void *))0x00414EA0)
/* the traders' list, built for the save only (0x14 bytes) */
#define FUN_004b1340_Traders_ctor    ((void (CC_THISCALL *)(void *))0x004B1340)
#define FUN_004b1180_Traders_dtor    ((void (CC_THISCALL *)(void *))0x004B1180)
#define TRADERS_SIZE                 0x14
#define VTBL_CUserLogoChunk          ((const void *)0x005D9914)

#define FUN_0055e400_SetProgress     ((void (CC_CDECL *)(int))0x0055E400)
#define FUN_0057cc60_NetSaveDone     ((void (CC_THISCALL *)(void *))0x0057CC60)

#define g_pLogic          GAME_VAR(char *, 0x00A32A28) /* +0x20 future events, +0x24 effects */
#define g_pAI             GAME_VAR(void *, 0x0065F01C)
#define g_pMapObjects     GAME_VAR(void *, 0x00A32A2C)
#define g_pScript         GAME_VAR(void *, 0x007792A0)
#define g_pGroups         GAME_VAR(void *, 0x0062C8DC)
#define g_pMapVisibility  GAME_VAR(void *, 0x0066063C)
#define g_pGameSettingsObj GAME_VAR(char *, 0x007B65C0) /* +0x290: game kind, 2 = network */
#define g_pNetGame        GAME_VAR(void *, 0x00A32A38)
#define g_saveProgress    GAME_VAR(int, 0x006548CC)
#define g_7b8b60          GAME_VAR(int, 0x007B8B60)
#define MSVCP60_AppendStr ((MsvcString * (CC_THISCALL *)(MsvcString *, const MsvcString *, unsigned, unsigned))IAT_PTR(0x005C14AC))

namespace game {
struct SaveLocals {
    alignas(8) uint8_t file[CHUNKFILE_SIZE];
    alignas(8) uint8_t traders[TRADERS_SIZE];
    const void        *logo; /* a CUserLogoChunk: only its vtable */
    volatile bool      fileAlive, tradersAlive;
};
}

/* 0x4E5C50: a section of the save: the name is traced, the section header is written when there is a name
 * (the second name, when given, is the one written), and the progress bar moves one step. The progress is
 * the step count times 100 over the total, clamped to the total (the count is signed: below 0 it is 0). */
void CC_CDECL S4R_WriteSection(CMapFile *f, const char *name, const char *alt)
{
    const char *s = alt ? alt : name;
    if (name)
        BBSupportTracePrintF(1, "%s", name);
    if (s)
        S4R_CMapFile_WriteSection(f, s);
    if (g_saveProgress < 1)
        g_saveProgress = 1;
    g_7b8b60 = g_7b8b60 + 1;
    if (g_7b8b60 < 0)
        g_7b8b60 = 0;
    else if (g_saveProgress < g_7b8b60)
        g_7b8b60 = g_saveProgress;
    FUN_0055e400_SetProgress((g_7b8b60 * 100) / g_saveProgress);
}

/* 0x4E5CD0: a persistent object: its section, then its chunk with the id */
void CC_CDECL S4R_WriteObject(CMapFile *f, unsigned id, unsigned a, void *obj, const char *name, const char *alt)
{
    S4R_WriteSection(f, name, alt);
    S4R_CMapFile_WriteObject(f, id, a, obj, 0);
}

/* 0x4E7270: the CURRENT part: the object at +0xB0 of the object at 0xA32A04 (its data at +0x18, null when there
 * is none), chunk 0x84 */
bool CC_CDECL S4R_SaveCurrent(CMapFile *f)
{
    char *p = GAME_VAR(char *, 0x00A32A04);
    char *q = *(char **)(p + 0xB0);
    S4R_CMapFile_WriteObject(f, 0x84, 0, q ? q + 0x18 : 0, 0);
    return true;
}

/* 0x4025C0: the WORLD part. The map's cells (size * size) get a flag buffer: the low nibble of a table entry
 * (0x9040F8, 20 bytes per entry) picked by a word of the list at 0x681DFC for each of the list's entries (the
 * rest stays zero). Then the chunks: the flags (0xD2), and the arrays at 0x6829A0 (dwords per cell, chunk 0xC8),
 * 0x681CF0 (bytes, 0xCD), 0x681E08 (words, 0xCA), 0x6829A4 (words, 0xC9), 0x681E0C (bytes, 0xCF), 0x681E04
 * (bytes, 0xD1); a null array is skipped. The object at 0x681CEC writes its part last (its Save with the file and
 * the chunk id 0xCC, a thiscall). The original's cleanup frame frees the flag buffer when an exception passes
 * through; this rebuild does not, so it leaks on a failed write (as S4R_CMapFile_WriteObject does). */
bool CC_CDECL S4R_SaveWorld(CMapFile *f)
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
        ORIG_CMapFile_WriteChunk(f, 0xD2, 0, cells, flags, 0);
    if (flags)
        game_delete(flags);

    void *arr;
    if ((arr = GAME_VAR(void *, 0x006829A0)) != 0)
        ORIG_CMapFile_WriteChunk(f, 0xC8, 0, cells * 4, arr, 0);
    if ((arr = GAME_VAR(void *, 0x00681CF0)) != 0)
        ORIG_CMapFile_WriteChunk(f, 0xCD, 0, cells, arr, 0);
    if ((arr = GAME_VAR(void *, 0x00681E08)) != 0)
        ORIG_CMapFile_WriteChunk(f, 0xCA, 0, cells * 2, arr, 0);
    if ((arr = GAME_VAR(void *, 0x006829A4)) != 0)
        ORIG_CMapFile_WriteChunk(f, 0xC9, 0, cells * 2, arr, 0);
    if ((arr = GAME_VAR(void *, 0x00681E0C)) != 0)
        ORIG_CMapFile_WriteChunk(f, 0xCF, 0, cells, arr, 0);
    if ((arr = GAME_VAR(void *, 0x00681E04)) != 0)
        ORIG_CMapFile_WriteChunk(f, 0xD1, 0, cells, arr, 0);

    void *obj = GAME_VAR(void *, 0x00681CEC);
    ((void (CC_THISCALL *)(void *, CMapFile *, unsigned))VFUNC(obj, 1))(obj, f, 0xCC);
    return true;
}

/* the body of the try block */
static void WriteChunks(SaveLocals *l, const MsvcString *path)
{
    void *f = l->file;
    S4R_CMapFile_ctor(CHUNKFILE(f), 0);
    l->fileAlive = true;
    BBSupportTracePrintF(1, "Opening file...");
    S4R_CMapFile_Open(CHUNKFILE(f), path, 2, 1);
    S4R_WriteSection(CHUNKFILE(f), "GENERAL", 0);
    S4R_SaveGeneral(CHUNKFILE(f));
    S4R_WriteSection(CHUNKFILE(f), "CURRENT", 0);
    S4R_SaveCurrent(CHUNKFILE(f));
    S4R_WriteSection(CHUNKFILE(f), "WORLD", 0);
    S4R_SaveWorld(CHUNKFILE(f));
    S4R_WriteObject(CHUNKFILE(f), 0x8E, 0, *(void **)(g_pLogic + 0x20), "FUTUREEVENTS", 0);
    char *effects = *(char **)(g_pLogic + 0x24);
    S4R_WriteObject(CHUNKFILE(f), 0x8F, 0, effects ? effects + 4 : NULL, "EFFECTS", 0);
    S4R_WriteObject(CHUNKFILE(f), 0x96, 0, g_pAI, "AI", 0);
    S4R_WriteSection(CHUNKFILE(f), "ES", 0);
    FUN_004a0140_EcoSectors_Save((void *)0x00779890, f);
    S4R_WriteSection(CHUNKFILE(f), "MAPOBJS", 0);
    FUN_00475610_MapObjects_Save(g_pMapObjects, f);
    S4R_WriteSection(CHUNKFILE(f), "DECOOBJS", 0);
    FUN_0040e120_DecoObjects_Save((void *)0x00682A38, f);
    S4R_WriteSection(CHUNKFILE(f), "PILES", 0);
    FUN_0041ad60_Piles_Save((void *)0x0068CF60, f);
    S4R_WriteSection(CHUNKFILE(f), "BUILDINGS", 0);
    FUN_00423f30_Buildings_Save((void *)0x006E4F80, f);
    S4R_WriteSection(CHUNKFILE(f), "SETTLERS", 0);
    FUN_00454b30_Settlers_Save((void *)0x0072C450, f);
    S4R_WriteSection(CHUNKFILE(f), "VEHICLES", 0);
    FUN_0046b7a0_Vehicles_Save((void *)0x00731EF8, f);
    S4R_WriteSection(CHUNKFILE(f), "FLYINGENTITIES", 0);
    FUN_0046ee00_Flying_Save((void *)0x00732BC0, f);
    S4R_WriteSection(CHUNKFILE(f), "ANIMALS", 0);
    FUN_00414ea0_Animals_Save((void *)0x0068CDB8, f);
    S4R_WriteObject(CHUNKFILE(f), 0x83, 0, g_pScript, "SCRIPT", 0);
    S4R_WriteObject(CHUNKFILE(f), 0x8C, 0, (void *)0x007D19AC, "PLAYERS", 0);
    S4R_WriteObject(CHUNKFILE(f), 0x85, 0, (void *)0x00795938, "STATISTIC1", 0);
    S4R_WriteObject(CHUNKFILE(f), 0x89, 0, (void *)0x0079F3C8, "STATISTIC2", 0);
    S4R_WriteObject(CHUNKFILE(f), 0x86, 0, g_pGroups, "GROUPS", 0);
    FUN_004b1340_Traders_ctor(l->traders);
    l->tradersAlive = true;
    S4R_WriteObject(CHUNKFILE(f), 0xA7, 0, l->traders, "TRADERS", 0);
    l->logo = VTBL_CUserLogoChunk;
    S4R_WriteObject(CHUNKFILE(f), 0x88, 0, (void *)&l->logo, "LOGO", 0);
    S4R_WriteObject(CHUNKFILE(f), 0x87, 0, g_pMapVisibility, "FOG", 0);
    BBSupportTracePrintF(1, "Closing file...");
    S4R_CMapFile_Close(CHUNKFILE(f));
    BBSupportTracePrintF(1, "All done.");
    l->tradersAlive = false;
    FUN_004b1180_Traders_dtor(l->traders);
    l->fileAlive = false;
    S4R_CMapFile_dtor(CHUNKFILE(f));
}

/* what the original unwinds before a catch body: the traders' list, then the chunk file */
static void UnwindLocals(SaveLocals *l)
{
    if (l->tradersAlive) {
        l->tradersAlive = false;
        FUN_004b1180_Traders_dtor(l->traders);
    }
    if (l->fileAlive) {
        l->fileAlive = false;
        S4R_CMapFile_dtor(CHUNKFILE(l->file));
    }
}

/* catch (CBBFileException&): 0 = no exception, 1 = caught */
static int __attribute__((noinline)) TryCatchFile(SaveLocals *l, const MsvcString *path)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        WriteChunks(l, path);
        CatchType_End(frame);
        return 0;
    }
    return 1;
}

/* catch (CS4InvalidMapException&) around it: 2 = caught */
static int __attribute__((noinline)) TryCatchInvalidMap(SaveLocals *l, const MsvcString *path)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, ".?AVCS4InvalidMapException@@")) {
        int r = TryCatchFile(l, path);
        CatchType_End(frame);
        return r;
    }
    return 2;
}

/* 0x4E5D10: save the game as name ("Save\" is put in front unless the name contains it) */
bool CC_CDECL S4R_WriteSave(const MsvcString *name)
{
    BBSupportTracePrintF(1, "Saving %s...", name->CStr());
    bool ok         = true;
    g_7b8b60        = 0;
    g_saveProgress  = 0x14;
    FUN_0055e400_SetProgress(0);
    MsvcString path;
    path.InitEmpty();
    bool hasDir = false;
    if (name->len >= 5)
        for (unsigned i = 0; i + 5 <= name->len && !hasDir; i++)
            hasDir = memcmp(name->ptr + i, "Save\\", 5) == 0;
    if (!hasDir)
        path.Assign("Save\\");
    MSVCP60_AppendStr(&path, name, 0, MSVCP60_npos);

    SaveLocals l;
    l.fileAlive    = false;
    l.tradersAlive = false;
    int r          = TryCatchInvalidMap(&l, &path);
    if (r != 0) {
        UnwindLocals(&l);
        BBSupportTracePrintF(1, r == 1 ? "File exception!" : "Invalid map exception!");
        ok = false;
    }
    if (*(int *)(g_pGameSettingsObj + 0x290) == 2)
        FUN_0057cc60_NetSaveDone(g_pNetGame);
    FUN_0055e400_SetProgress(0);
    path.Free();
    return ok;
}

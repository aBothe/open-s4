/*
 * savegame.cpp - writing a save game: 0x4E5D10
 *
 * Called by CStateGame::HandleEvent (gameinput.cpp, events 0x29 / 0xFA8) with the file name. The save
 * file is a chunk file (the BaseLib class at 0x403810, 0x480 bytes on the stack): a named section
 * (0x4E5C50) or a persistent object with a chunk id (0x4E5CD0) for each part of the game, written by
 * the parts themselves (still original). The order of the chunks is the file format.
 *
 * The original wraps the writing in try { } catch (CBBFileException&) { } catch (CS4InvalidMapException&)
 * { }: both trace a message and make the result false. They are emulated with two nested SEH catch
 * frames (msvc6.h, CATCH_TYPE_TRY); the objects the original destroys while unwinding (the chunk file
 * and the traders' list) are destroyed by hand before the catch body, in the same order.
 */
#include "s4.h"

/* the chunk file of the save game */
#define FUN_00403810_ChunkFile_ctor  ((void (CC_THISCALL *)(void *, int))0x00403810)
#define FUN_00403f90_ChunkFile_Open  ((void (CC_THISCALL *)(void *, const MsvcString *, int, int))0x00403F90)
#define FUN_00404220_ChunkFile_Close ((void (CC_THISCALL *)(void *))0x00404220)
#define FUN_00403ce0_ChunkFile_dtor  ((void (CC_THISCALL *)(void *))0x00403CE0)
#define CHUNKFILE_SIZE               0x480
#define FUN_004e5c50_WriteSection    ((void (CC_CDECL *)(void *, const char *, int))0x004E5C50)
#define FUN_004e5cd0_WriteObject     ((void (CC_CDECL *)(void *, int, int, void *, const char *, int))0x004E5CD0)

/* the parts that write themselves */
#define FUN_004e6e90_SaveGeneral     ((void (CC_CDECL *)(void *))0x004E6E90)
#define FUN_004e7270_SaveCurrent     ((void (CC_CDECL *)(void *))0x004E7270)
#define FUN_004025c0_SaveWorld       ((void (CC_CDECL *)(void *))0x004025C0)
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

struct SaveLocals {
    alignas(8) uint8_t file[CHUNKFILE_SIZE];
    alignas(8) uint8_t traders[TRADERS_SIZE];
    const void        *logo; /* a CUserLogoChunk: only its vtable */
    volatile bool      fileAlive, tradersAlive;
};

/* the body of the try block */
static void WriteChunks(SaveLocals *l, const MsvcString *path)
{
    void *f = l->file;
    FUN_00403810_ChunkFile_ctor(f, 0);
    l->fileAlive = true;
    BBSupportTracePrintF(1, "Opening file...");
    FUN_00403f90_ChunkFile_Open(f, path, 2, 1);
    FUN_004e5c50_WriteSection(f, "GENERAL", 0);
    FUN_004e6e90_SaveGeneral(f);
    FUN_004e5c50_WriteSection(f, "CURRENT", 0);
    FUN_004e7270_SaveCurrent(f);
    FUN_004e5c50_WriteSection(f, "WORLD", 0);
    FUN_004025c0_SaveWorld(f);
    FUN_004e5cd0_WriteObject(f, 0x8E, 0, *(void **)(g_pLogic + 0x20), "FUTUREEVENTS", 0);
    char *effects = *(char **)(g_pLogic + 0x24);
    FUN_004e5cd0_WriteObject(f, 0x8F, 0, effects ? effects + 4 : NULL, "EFFECTS", 0);
    FUN_004e5cd0_WriteObject(f, 0x96, 0, g_pAI, "AI", 0);
    FUN_004e5c50_WriteSection(f, "ES", 0);
    FUN_004a0140_EcoSectors_Save((void *)0x00779890, f);
    FUN_004e5c50_WriteSection(f, "MAPOBJS", 0);
    FUN_00475610_MapObjects_Save(g_pMapObjects, f);
    FUN_004e5c50_WriteSection(f, "DECOOBJS", 0);
    FUN_0040e120_DecoObjects_Save((void *)0x00682A38, f);
    FUN_004e5c50_WriteSection(f, "PILES", 0);
    FUN_0041ad60_Piles_Save((void *)0x0068CF60, f);
    FUN_004e5c50_WriteSection(f, "BUILDINGS", 0);
    FUN_00423f30_Buildings_Save((void *)0x006E4F80, f);
    FUN_004e5c50_WriteSection(f, "SETTLERS", 0);
    FUN_00454b30_Settlers_Save((void *)0x0072C450, f);
    FUN_004e5c50_WriteSection(f, "VEHICLES", 0);
    FUN_0046b7a0_Vehicles_Save((void *)0x00731EF8, f);
    FUN_004e5c50_WriteSection(f, "FLYINGENTITIES", 0);
    FUN_0046ee00_Flying_Save((void *)0x00732BC0, f);
    FUN_004e5c50_WriteSection(f, "ANIMALS", 0);
    FUN_00414ea0_Animals_Save((void *)0x0068CDB8, f);
    FUN_004e5cd0_WriteObject(f, 0x83, 0, g_pScript, "SCRIPT", 0);
    FUN_004e5cd0_WriteObject(f, 0x8C, 0, (void *)0x007D19AC, "PLAYERS", 0);
    FUN_004e5cd0_WriteObject(f, 0x85, 0, (void *)0x00795938, "STATISTIC1", 0);
    FUN_004e5cd0_WriteObject(f, 0x89, 0, (void *)0x0079F3C8, "STATISTIC2", 0);
    FUN_004e5cd0_WriteObject(f, 0x86, 0, g_pGroups, "GROUPS", 0);
    FUN_004b1340_Traders_ctor(l->traders);
    l->tradersAlive = true;
    FUN_004e5cd0_WriteObject(f, 0xA7, 0, l->traders, "TRADERS", 0);
    l->logo = VTBL_CUserLogoChunk;
    FUN_004e5cd0_WriteObject(f, 0x88, 0, &l->logo, "LOGO", 0);
    FUN_004e5cd0_WriteObject(f, 0x87, 0, g_pMapVisibility, "FOG", 0);
    BBSupportTracePrintF(1, "Closing file...");
    FUN_00404220_ChunkFile_Close(f);
    BBSupportTracePrintF(1, "All done.");
    l->tradersAlive = false;
    FUN_004b1180_Traders_dtor(l->traders);
    l->fileAlive = false;
    FUN_00403ce0_ChunkFile_dtor(f);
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
        FUN_00403ce0_ChunkFile_dtor(l->file);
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

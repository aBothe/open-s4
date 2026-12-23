/**
 * @file CSavegame.cpp
 * @brief CSavegame: writing a save game (0x4E5D10)
 * @details
 *   The path `Save\<name>`, the chunk file and its chunks in their order (GENERAL, CURRENT, WORLD, future events,
 *   effects, AI, eco sectors, map objects, deco objects, piles, buildings, settlers, vehicles, flying entities, animals,
 *   script, players, statistics, groups, traders, logo, fog). The original's `catch (CBBFileException&)` and
 *   `catch (CS4InvalidMapException&)` are two nested SEH frames.
 *   The section and object writers are rebuilt (`S4R_WriteSection` 0x4E5C50 with the progress bar, `S4R_WriteObject`
 *   0x4E5CD0). Their chunk parts are in `io/CMapFile_Chunks.cpp` (the section header 0x405020, the object chunk
 *   0x404F80). The parts CURRENT (`S4R_SaveCurrent`, 0x4E7270) and WORLD (`S4R_SaveWorld`, 0x4025C0: the flag buffer of
 *   the cells and the map arrays, then the object at 0x681CEC) are rebuilt here. GENERAL (`S4R_SaveGeneral`, 0x4E6E90)
 *   is in `game/CGameChunkGeneral.cpp`. Every part writer is rebuilt (see `SaveGameWriter_Objects.cpp`), and so is the
 *   chunk record writer 0x404AF0 (`io/CMapFile_Chunks.cpp`, with `io/ChunkRecord.cpp`). The packing inside it is still
 *   the original encoder (see "Packed format").
 *   Checked: a save of the rebuilt writers loads in the rebuilt game and in the original's loader (the rebuilt game's
 *   load of `savetest` saves, `tools/test/loadtest.ps1`). The trace lines of a rebuilt and an original quick save are
 *   identical (Saving, Opening, Closing, All done). The two files differ in size (414130 and 414243 bytes), which the
 *   packed format hides, so there is no byte comparison.
 *   Rebuild difference: the buffers of 0x404F80 (the object's stream) and of WORLD (the flag buffer) are not freed when
 *   an exception passes through them (the original's cleanup frames do that), so they leak on a failed write.
 */

/*
 * CSavegame.cpp - writing a save game: 0x4E5D10
 *
 * Called by CStateGame::HandleEvent (CStateGame_Input.cpp, events 0x29 / 0xFA8) with the file name. The save
 * file is a chunk file (io::CMapFile, 0x480 bytes on the stack); the game's parts write into it through
 * SaveGameWriter (SaveGameWriter.cpp), which owns the sections, the progress bar and the parts' order here. The
 * eco sectors part and the chunk record writer 0x404AF0 are still original. The order of the chunks is the file
 * format.
 *
 * The original wraps the writing in try { } catch (CBBFileException&) { } catch (CS4InvalidMapException&)
 * { }: both trace a message and make the result false. They are emulated with two nested SEH catch
 * frames (msvc6.h, CATCH_TYPE_TRY); the objects the original destroys while unwinding (the chunk file
 * and the traders' list) are destroyed by hand before the catch body, in the same order.
 */
#include "game/map/MapVisibility.hpp"
#include "s4.h"
#include "io/CMapFile.hpp"
#include "game/savegame/SaveGameWriter.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/statistics/CStatisticArchive.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/net/CNetGame.hpp"
#include "game/trade/CInternationalTrader.hpp"

using msvc6::CatchTypeFrame;
using msvc6::MsvcString;

/* the parts that write themselves */
/* the traders' list, built for the save only (0x14 bytes) */
#define FUN_004b1340_Traders_ctor    ((void (CC_THISCALL *)(void *))0x004B1340)
#define TRADERS_SIZE                 0x14
#define VTBL_CUserLogoChunk          ((const void *)0x005D9914)

#define FUN_0055e400_SetProgress     ((void (CC_CDECL *)(int))0x0055E400)

#define g_pGroups         GAME_VAR(void *, 0x0062C8DC)
#define g_saveProgress    GAME_VAR(int, 0x006548CC)
#define g_7b8b60          GAME_VAR(int, 0x007B8B60)
#define MSVCP60_AppendStr ((MsvcString * (CC_THISCALL *)(MsvcString *, const MsvcString *, unsigned, unsigned))IAT_PTR(0x005C14AC))

namespace game::savegame {
struct SaveLocals {
    alignas(8) uint8_t file[CHUNKFILE_SIZE];
    alignas(8) uint8_t traders[TRADERS_SIZE];
    const void        *logo; /* a CUserLogoChunk: only its vtable */
    volatile bool      fileAlive, tradersAlive;
};
}

/* the body of the try block */
static void WriteChunks(game::savegame::SaveLocals *l, const MsvcString *path)
{
    io::CMapFile *f = (io::CMapFile *)l->file;   /* the bytes of the local chunk file */
    f->Construct(0);
    l->fileAlive = true;
    BBSupportTracePrintF(1, "Opening file...");
    f->Open(path, 2, true);
    game::savegame::SaveGameWriter w(f);
    w.WriteSection("GENERAL", 0);
    w.SaveGeneral();
    w.WriteSection("CURRENT", 0);
    w.SaveCurrent();
    w.WriteSection("WORLD", 0);
    w.SaveWorld();
    w.WriteObject(0x8E, 0, *(void **)(reinterpret_cast<char *>(game::simulation::CLogic::Current()) + 0x20), "FUTUREEVENTS", 0);
    char *effects = *(char **)(reinterpret_cast<char *>(game::simulation::CLogic::Current()) + 0x24);
    w.WriteObject(0x8F, 0, effects ? effects + 4 : NULL, "EFFECTS", 0);
    w.WriteObject(0x96, 0, game::ai::CAIMain::Current(), "AI", 0);
    w.WriteSection("ES", 0);
    w.SaveEcoSectors(&game::ecosector::CEcoSectorManager::Instance());
    w.WriteSection("MAPOBJS", 0);
    w.SaveMapObjects(game::simulation::CMapObjectMgr::Current());
    w.WriteSection("DECOOBJS", 0);
    w.SaveDecoObjects(&::game::simulation::CDecoObjects::Instance());
    w.WriteSection("PILES", 0);
    w.SavePiles(game::simulation::CPileManager::Instance());
    w.WriteSection("BUILDINGS", 0);
    w.SaveBuildings(::game::buildings::CBuildingLists::Instance());
    w.WriteSection("SETTLERS", 0);
    w.SaveSettlers(&game::simulation::CSettlers::Instance());
    w.WriteSection("VEHICLES", 0);
    w.SaveVehicles((void *)0x00731EF8);
    w.WriteSection("FLYINGENTITIES", 0);
    w.SaveFlyingEntities((void *)0x00732BC0);
    w.WriteSection("ANIMALS", 0);
    w.SaveAnimals(&::game::animals::CAnimalManager::Instance());
    w.WriteObject(0x83, 0, game::script::CGameScriptManager::OfGameRun(), "SCRIPT", 0);
    w.WriteObject(0x8C, 0, (void *)0x007D19AC, "PLAYERS", 0);
    w.WriteObject(0x85, 0, &game::statistics::CStatistic::Instance(), "STATISTIC1", 0);
    w.WriteObject(0x89, 0, &game::statistics::CStatisticArchive::Instance(), "STATISTIC2", 0);
    w.WriteObject(0x86, 0, g_pGroups, "GROUPS", 0);
    FUN_004b1340_Traders_ctor(l->traders);
    l->tradersAlive = true;
    w.WriteObject(0xA7, 0, l->traders, "TRADERS", 0);
    l->logo = VTBL_CUserLogoChunk;
    w.WriteObject(0x88, 0, (void *)&l->logo, "LOGO", 0);
    w.WriteObject(0x87, 0, ::game::map::MapVisibilityObject(), "FOG", 0);
    BBSupportTracePrintF(1, "Closing file...");
    f->Close();
    BBSupportTracePrintF(1, "All done.");
    l->tradersAlive = false;
    S4R_CInternationalTrader_SetVtableOnly(reinterpret_cast<game::trade::CInternationalTrader *>(l->traders));
    l->fileAlive = false;
    f->Destruct();
}

/* what the original unwinds before a catch body: the traders' list, then the chunk file */
static void UnwindLocals(game::savegame::SaveLocals *l)
{
    if (l->tradersAlive) {
        l->tradersAlive = false;
        S4R_CInternationalTrader_SetVtableOnly(reinterpret_cast<game::trade::CInternationalTrader *>(l->traders));
    }
    if (l->fileAlive) {
        l->fileAlive = false;
        ((io::CMapFile *)l->file)->Destruct();
    }
}

/* catch (CBBFileException&): 0 = no exception, 1 = caught */
static int __attribute__((noinline)) TryCatchFile(game::savegame::SaveLocals *l, const MsvcString *path)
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
static int __attribute__((noinline)) TryCatchInvalidMap(game::savegame::SaveLocals *l, const MsvcString *path)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, MSVC_TYPE_CS4INVALIDMAPEXCEPTION)) {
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

    game::savegame::SaveLocals l;
    l.fileAlive    = false;
    l.tradersAlive = false;
    int r          = TryCatchInvalidMap(&l, &path);
    if (r != 0) {
        UnwindLocals(&l);
        BBSupportTracePrintF(1, r == 1 ? "File exception!" : "Invalid map exception!");
        ok = false;
    }
    if (game::CGameSettings::Current()->m_gameMode == 2)
        S4R_CNetGame_NetSaveDone(game::net::CNetGame::Current());
    FUN_0055e400_SetProgress(0);
    path.Free();
    return ok;
}

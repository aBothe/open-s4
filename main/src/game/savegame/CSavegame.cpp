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
#include "game/simulation/FlyingEntityBuckets.hpp"
#include "util/BlockPool.hpp"
#include "io/CMapFile.hpp"
#include "game/savegame/SaveGameWriter.hpp"
#include "game/CGroupMgr.hpp"
#include "game/ai/CAIMain.hpp"
#include "WrapperTrace.hpp"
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
#include "game/CGameSettings.hpp"
#include "game/CGameType.hpp"
#include "game/map/CFogging.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/savegame/CGameChunkGeneral.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "game/states/CStateGame.hpp"
#include "UnwindGuard.hpp"
#include "CInputProcessor.hpp"
#include "game/savegame/SaveHeader.hpp"
#include "msvc6_crt.h"
#include "BBSupportImports.h"
#include "msvc6_msvcp.h"

using msvc6::CatchAllFrame;
using msvc6::CatchTypeFrame;
using msvc6::MsvcString;

/* the parts that write themselves */
/* the traders' list, built for the save only (0x14 bytes) */
#define TRADERS_SIZE                 0x14
#define VTBL_CUserLogoChunk          ((const void *)0x005D9914)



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
    w.SaveVehicles((void *)&util::BlockPool::Instance());
    w.WriteSection("FLYINGENTITIES", 0);
    w.SaveFlyingEntities((void *)&game::simulation::FlyingEntityBuckets::Instance());
    w.WriteSection("ANIMALS", 0);
    w.SaveAnimals(&::game::animals::CAnimalManager::Instance());
    w.WriteObject(0x83, 0, game::script::CGameScriptManager::OfGameRun(), "SCRIPT", 0);
    w.WriteObject(0x8C, 0, (void *)0x007D19AC, "PLAYERS", 0);
    w.WriteObject(0x85, 0, &game::statistics::CStatistic::Instance(), "STATISTIC1", 0);
    w.WriteObject(0x89, 0, &game::statistics::CStatisticArchive::Instance(), "STATISTIC2", 0);
    w.WriteObject(0x86, 0, ::CGroupMgr::Current(), "GROUPS", 0);
    reinterpret_cast<game::trade::CInternationalTrader *>(l->traders)->Construct();
    l->tradersAlive = true;
    w.WriteObject(0xA7, 0, l->traders, "TRADERS", 0);
    l->logo = VTBL_CUserLogoChunk;
    w.WriteObject(0x88, 0, (void *)&l->logo, "LOGO", 0);
    w.WriteObject(0x87, 0, ::game::map::MapVisibilityObject(), "FOG", 0);
    BBSupportTracePrintF(1, "Closing file...");
    f->Close();
    BBSupportTracePrintF(1, "All done.");
    l->tradersAlive = false;
    reinterpret_cast<game::trade::CInternationalTrader *>(l->traders)->SetVtableOnly();
    l->fileAlive = false;
    f->Destruct();
}

/* what the original unwinds before a catch body: the traders' list, then the chunk file */
static void UnwindLocals(game::savegame::SaveLocals *l)
{
    if (l->tradersAlive) {
        l->tradersAlive = false;
        reinterpret_cast<game::trade::CInternationalTrader *>(l->traders)->SetVtableOnly();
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
    game::savegame::SaveGameWriter::ProgressDone()  = 0;
    game::savegame::SaveGameWriter::ProgressTotal() = 0x14;
    game::savegame::SaveGameWriter::SetProgress(0);
    MsvcString path;
    path.InitEmpty();
    bool hasDir = false;
    if (name->len >= 5)
        for (unsigned i = 0; i + 5 <= name->len && !hasDir; i++)
            hasDir = memcmp(name->ptr + i, "Save\\", 5) == 0;
    if (!hasDir)
        path.Assign("Save\\");
    msvcp_string_append_substr(&path, name, 0, MSVCP60_npos);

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
        game::net::CNetGame::Current()->NetSaveDone();
    game::savegame::SaveGameWriter::SetProgress(0);
    path.Free();
    return ok;
}

/* ---------------------------------------------------------------------------
 * 0x4E55F0 (cdecl, one argument: the save's name; ret 0; al): load the running game from a save. "Save\\" is put in
 * front of the name unless it starts with it. The order of the chunks is the reverse of the writer above. A failed
 * international trader chunk is ignored (catch (...)); a file exception or an invalid map makes the result false.
 * ------------------------------------------------------------------------- */
namespace {
/* the loaders of managers that are not rebuilt (thiscall, the file; ret 4), and the map loader (cdecl) */
using LoadMapFileFn = void (CC_CDECL *)(io::CMapFile *, int);
using LoadEcoSectorsFn = void (CC_THISCALL *)(game::ecosector::CEcoSectorManager *, io::CMapFile *);
using LoadMapObjectsFn = void (CC_THISCALL *)(game::simulation::CMapObjectMgr *, io::CMapFile *);
using LoadBuildingsFn = void (CC_THISCALL *)(game::buildings::CBuildingLists *, io::CMapFile *);
using LoadVehiclesFn = void (CC_THISCALL *)(util::BlockPool *, io::CMapFile *);
using LoadFlyingFn = void (CC_THISCALL *)(game::simulation::FlyingEntityBuckets *, io::CMapFile *);
using LoadDecoFn = void (CC_THISCALL *)(game::simulation::CDecoObjects *, io::CMapFile *);
}

/* the international trader chunk: the trader object lives for this read only */
static void __attribute__((noinline)) ReadTraderChunk(io::CMapFile *f)
{
    alignas(8) uint8_t storage[TRADERS_SIZE];
    game::trade::CInternationalTrader *const trader = reinterpret_cast<game::trade::CInternationalTrader *>(storage);
    trader->Construct();
    msvc6::UnwindGuard release([trader] { trader->SetVtableOnly(); });
    f->ReadChunk(0xA7, 0, trader, 0);
    BBSupportTracePrintF(1, "\tLoad GAME_CHUNK_InternationalTrader\t\tok");
}

/* try { ... } catch (...) {} around it */
static void __attribute__((noinline)) TryReadTraderChunk(io::CMapFile *f)
{
    volatile msvc6::CatchAllFrame frame;
    if (CATCH_ALL_TRY(frame)) {
        ReadTraderChunk(f);
        CatchAll_End(frame);
    }
}

/* vtable slot 3 of the AI manager (CAIMain::Start, 0x50AED0; the only body of the slot, rebuilt): called directly */
static void CallAIMainStart(game::ai::CAIMain *ai)
{
    S4R_COUNT_WRAPPER(CAIMain_Start);
    if (S4R_WRAPPER_VIRTUAL(CAIMain_Start))
        ((void (CC_THISCALL *)(void *))VFUNC(ai, 3))(ai);
    else
        ai->Start();
}

/* the body of the try block */
static void __attribute__((noinline)) ReadSaveChunks(const MsvcString *path)
{
    BBSupportTracePrintF(1, "------------------------------------------------------------------");
    BBSupportTracePrintF(1, "Start loading %s", path->CStr());

    MsvcString fileName;
    fileName.InitEmpty();
    msvc6::UnwindGuard freeName([&] { fileName.Free(); });
    fileName.Assign(*path);
    if (strstr(fileName.CStr(), "Save\\") != fileName.CStr()) {
        MsvcString prefix, joined;
        prefix.InitEmpty();
        msvc6::UnwindGuard freePrefix([&] { prefix.Free(); });
        prefix.Assign("Save\\");
        msvc6::OperatorPlusString(&joined, &prefix, path);
        msvc6::UnwindGuard freeJoined([&] { joined.Free(); });
        fileName.Assign(joined);
    }

    alignas(8) uint8_t storage[sizeof(io::CMapFile)];
    io::CMapFile *const f = reinterpret_cast<io::CMapFile *>(storage);
    f->Construct(0);
    msvc6::UnwindGuard closeFile([f] { f->Destruct(); });
    f->Open(&fileName, 1, true);
    BBSupportTracePrintF(1, "\tOpen map file\t\tok");
    game::movement::WalkTables::Initialize();
    reinterpret_cast<LoadMapFileFn>(0x004022D0)(f, game::CGameSettings::Current()->m_mapSize);
    BBSupportTracePrintF(1, "\tLoad LoadMap\t\tok");
    reinterpret_cast<LoadEcoSectorsFn>(0x004A0530)(&game::ecosector::CEcoSectorManager::Instance(), f);
    BBSupportTracePrintF(1, "\tLoad EsMgr\t\tok");
    reinterpret_cast<LoadMapObjectsFn>(0x00475A50)(game::simulation::CMapObjectMgr::Current(), f);
    BBSupportTracePrintF(1, "\tLoad MapObjectMgr\t\tok");
    game::simulation::CPileManager::Instance()->Load(*f);
    BBSupportTracePrintF(1, "\tLoad PileMgr\t\tok");
    ::game::animals::CAnimalManager::Instance().Load(*f);
    BBSupportTracePrintF(1, "\tLoad AnimalMgr\t\tok");

    S4R_ClearTables4B12F0();
    TryReadTraderChunk(f);

    reinterpret_cast<LoadBuildingsFn>(0x00424360)(&::game::buildings::CBuildingLists::Instance(), f);
    BBSupportTracePrintF(1, "\tLoad BuildingMrg\t\tok");
    game::simulation::CSettlers::Instance().Load(*f);
    BBSupportTracePrintF(1, "\tLoad SettlerMgr\t\tok");
    reinterpret_cast<LoadVehiclesFn>(0x0046B990)(&util::BlockPool::Instance(), f);
    BBSupportTracePrintF(1, "\tLoad VehicleMgr\t\tok");
    reinterpret_cast<LoadFlyingFn>(0x0046F030)(&game::simulation::FlyingEntityBuckets::Instance(), f);
    BBSupportTracePrintF(1, "\tLoad FlyingMgr\t\tok");
    f->ReadChunk(0x8E, 0, game::simulation::CLogic::Current()->objectAt20, 1);
    BBSupportTracePrintF(1, "\tLoad FUTURE_EVENTS\t\tok");
    char *const effects = reinterpret_cast<char *>(game::simulation::CLogic::Current()->effects);
    f->ReadChunk(0x8F, 0, effects ? effects + 4 : nullptr, 1); /* the effects' second base */
    BBSupportTracePrintF(1, "\tLoad GAME_CHUNK_EFFECTS\t\tok");
    reinterpret_cast<LoadDecoFn>(0x0040E370)(&::game::simulation::CDecoObjects::Instance(), f);
    BBSupportTracePrintF(1, "\tLoad DecoObjMgr\t\tok");
    f->ReadChunk(0x83, 0, game::script::CGameScriptManager::OfGameRun(), 0);
    BBSupportTracePrintF(1, "\tLoad GAME_CHUNK_SCRIPT\t\tok");
    f->ReadChunk(0x8C, 0, reinterpret_cast<void *>(0x007D19AC), 0); /* the player table */
    BBSupportTracePrintF(1, "\tLoad GAME_CHUNK_PLAYER_GAMEDATA\t\tok");
    f->ReadChunk(0x85, 0, &game::statistics::CStatistic::Instance(), 0);
    f->ReadChunk(0x89, 0, &game::statistics::CStatisticArchive::Instance(), 0);
    BBSupportTracePrintF(1, "\tLoad GAME_CHUNK_STATISTIC\t\tok");

    /* the group manager's slot 2 empties it before the load */
    ::CGroupMgr::Current()->CallClearEntries();
    f->ReadChunk(0x86, 0, ::CGroupMgr::Current(), 0);
    BBSupportTracePrintF(1, "\tLoad GAME_CHUNK_GROUP\t\tok");
    f->ReadChunk(0x87, 0, ::game::map::MapVisibilityObject(), 0);
    BBSupportTracePrintF(1, "\tLoad GAME_CHUNK_FOGMAP\t\tok");
    /* likewise the AI manager's slot 3 */
    CallAIMainStart(game::ai::CAIMain::Current());
    f->ReadChunk(0x96, 0, game::ai::CAIMain::Current(), 1);
    BBSupportTracePrintF(1, "\tLoad GAME_CHUNK_AI\t\tok");

    /* the GENERAL chunk again, for the random generator's state (only the vptr is set before the read) */
    game::savegame::CGameChunkGeneral general;
    general.vptr = VTBL_SaveHeader;
    f->ReadChunk(0x82, 0, &general, 0);
    game::CGameType::Running().tick = game::CGameSettings::Current()->m_298;
    game::CGameType &running = game::CGameType::Running();
    running.random.seed = general.f850;
    running.random.counter = general.f854;

    f->Close();
    game::simulation::CDecoObjects::MarkLoadedKindCells();
    game::savegame::SaveGameWriter::SetProgress(0);
    BBSupportTracePrintF(1, "All Done");
    BBSupportTracePrintF(1, "------------------------------------------------------------------");
}

/* catch (CBBFileException&): 0 = no exception, 1 = caught */
static int __attribute__((noinline)) TryLoadFile(const MsvcString *path)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        ReadSaveChunks(path);
        CatchType_End(frame);
        return 0;
    }
    return 1;
}

/* catch (CS4InvalidMapException&) around it: 2 = caught */
static int __attribute__((noinline)) TryLoadInvalidMap(const MsvcString *path)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, MSVC_TYPE_CS4INVALIDMAPEXCEPTION)) {
        const int r = TryLoadFile(path);
        CatchType_End(frame);
        return r;
    }
    return 2;
}

bool CC_CDECL S4R_ReadSave(const MsvcString *name)
{
    MsvcString path;
    path.InitEmpty();
    msvc6::UnwindGuard freePath([&] { path.Free(); });
    path.Assign(*name);
    /* slot 13 of the object at 0x65D6D0 gets the path (before the try block) */
    void *const files = ::game::states::menus::CStateEndStatistic::Obj65D6D0();
    ((void (CC_THISCALL *)(void *, MsvcString *))VFUNC(files, 13))(files, &path);
    S4R_Trace("CGame loadgame\n");
    return TryLoadInvalidMap(&path) == 0;
}

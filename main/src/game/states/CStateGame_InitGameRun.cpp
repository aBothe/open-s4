/*
 * CStateGame_InitGameRun.cpp - the game load of the running game: 0x4E4710 (cdecl, no arguments, returns bool in al)
 *
 * Called by CStateGame::Construct (CStateGame_Dtor.cpp) after the game type and settings exist. It resets the two
 * trace rings, writes the "CGameRun::Init()" trace entry, then creates the game's objects and stores them in their
 * globals in this order:
 *   A  0x14DC bytes, constructor 0x473030 (returns this), global 0xA32A24 (GoalTable::Current)
 *   B  0x24 bytes, CMapObjectMgr::Construct (0x475150), global 0xA32A2C
 *   C  0x63C bytes, CGameScriptManager constructor (0x47D740), global 0x7792A0; for game type mode 3 its callback
 *      at +0x638 is 0x485480
 *   D  0x3C bytes, constructor 0x4B2680, global 0xA32A28 (CLogic::Current)
 *   E  0x1C bytes, CLogicRingBuffer (primary vtable 0x5DC3FC, secondary vtable 0x5DC3F0 at +0x18), its 0x400 element
 *      buffer of 0x20-byte CEvn_Logic entries (cookie 0x400 in front, constructor 0x4E73E0), stored at CStateGame+0xB0
 * Then the setup steps run (player settings, statistics, the tables, the save or the map with its scripts, the AI, the
 * eco sectors, the animals). A save that fails to load returns false early; every other path returns true.
 *
 * The objects are kept on success. Each block is guarded by msvc6::UnwindGuard until it is stored, so a throw during the
 * load frees the blocks that are not yet owned by a global (the original's unwind states 0 to 5). The unwind actions of
 * the original's FuncInfo (magic 0x19930520, six states, no try block) are reproduced this way.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "UnwindGuard.hpp"
#include "msvc6_ehvec.h"
#include "CInputProcessor.hpp"
#include "CLogicRingBuffer.hpp"
#include "CRingBuffer_CEvn_Logic.hpp"
#include "util/CTraceRing.hpp"
#include "game/CGameSettings.hpp"
#include "game/CGameType.hpp"
#include "game/CGroupMgr.hpp"
#include "game/CPlayerManager.hpp"
#include "game/LoadMapAndScripts.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/animals/CAnimalManager.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/StartResourceLoop.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/states/CStateGame.hpp"
#include "game/GameRunFlags.hpp"
#include "game/roles/GoalTable.hpp"

namespace game::states::game {

namespace {

/* a thiscall constructor (or member) that takes one stack-free argument: the object; the original returns this in eax */
using ThisCallCtor = void *(CC_THISCALL *)(void *);
using ThisCallProc = void(CC_THISCALL *)(void *);

} // namespace

bool CStateGame::InitGameRun()
{
    util::CTraceRing::Instance().Reset();
    util::CTraceRing::Evaluation().Reset();
    if (util::STraceEntry *entry = util::CTraceRing::Instance().Next())
        entry->format = "==> CGameRun::Init()...";

    /* A: 0x14DC bytes, constructor 0x473030 (returns this); the pointer goes to the global at 0xA32A24 (GoalTable::Current) */
    void *blockA = game_new(0x14DC);
    msvc6::UnwindGuard guardA([&blockA] {
        if (blockA)
            game_delete(blockA);
    });
    void *const objA = blockA ? reinterpret_cast<ThisCallCtor>(EXE_ADDRESS(0x00473030))(blockA) : nullptr;
    ::game::roles::GoalTable::Current() = static_cast<::game::roles::GoalTable *>(objA);
    guardA.Dismiss();

    /* B: 0x24 bytes, CMapObjectMgr::Construct (0x475150); the global at 0xA32A2C */
    void *blockB = game_new(0x24);
    msvc6::UnwindGuard guardB([&blockB] {
        if (blockB)
            game_delete(blockB);
    });
    ::game::simulation::CMapObjectMgr *const objB =
        blockB ? S4R_CMapObjectMgr_Construct(static_cast<::game::simulation::CMapObjectMgr *>(blockB)) : nullptr;
    ::game::simulation::CMapObjectMgr::Current() = objB;
    guardB.Dismiss();

    /* the three setup steps before the objects C and D (they touch only their own globals) */
    reinterpret_cast<ThisCallProc>(EXE_ADDRESS(0x00456610))(reinterpret_cast<void *>(EXE_ADDRESS(0x0072C450)));
    reinterpret_cast<void (*)(void)>(EXE_ADDRESS(0x00425D40))();
    ::game::simulation::CDecoObjects::Instance().EnsureObjectInfoLoaded();
    reinterpret_cast<void (*)(void)>(EXE_ADDRESS(0x0046C600))();

    /* C: 0x63C bytes, the script manager constructor (0x47D740); the global at 0x7792A0 */
    void *blockC = game_new(0x63C);
    msvc6::UnwindGuard guardC([&blockC] {
        if (blockC)
            game_delete(blockC);
    });
    ::game::script::CGameScriptManager *const objC =
        blockC ? S4R_CGameScriptManager_ctor(static_cast<::game::script::CGameScriptManager *>(blockC)) : nullptr;
    ::game::script::CGameScriptManager::OfGameRun() = objC;
    if (objC && ::game::CGameType::Current()->modeIndex == 3)
        *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(objC) + 0x638) = reinterpret_cast<void *>(EXE_ADDRESS(0x00485480));
    guardC.Dismiss();

    /* the AI manager's slot 2 (the original calls [vtable + 8] with no arguments) */
    if (::game::ai::CAIMain *const ai = ::game::ai::CAIMain::Current())
        reinterpret_cast<ThisCallProc>(VFUNC(ai, 2))(ai);

    /* D: 0x3C bytes, constructor 0x4B2680; the global at 0xA32A28 (CLogic::Current) */
    void *blockD = game_new(0x3C);
    msvc6::UnwindGuard guardD([&blockD] {
        if (blockD)
            game_delete(blockD);
    });
    void *const objD = blockD ? reinterpret_cast<ThisCallCtor>(EXE_ADDRESS(0x004B2680))(blockD) : nullptr;
    ::game::simulation::CLogic::Current() = reinterpret_cast<::game::simulation::CLogic *>(objD);
    guardD.Dismiss();

    /* the group manager's slot 2 (no arguments), then the event tables of the input processor */
    CGroupMgr *const groupMgr = CGroupMgr::Current();
    groupMgr->CallClearEntries();
    S4R_ResetEventTables4AA550(reinterpret_cast<uint8_t *>(EXE_ADDRESS(0x00794B98)));

    /* E: 0x1C bytes, the CLogicRingBuffer; its element buffer (0x8004 bytes) is built while E is being set up */
    void *blockE = game_new(0x1C);
    msvc6::UnwindGuard guardE([&blockE] {
        if (blockE)
            game_delete(blockE);
    });
    void *ringBuffer = nullptr;
    if (blockE) {
        auto *ring = static_cast<CRingBuffer_CEvn_Logic *>(blockE);
        ring->vtable = reinterpret_cast<void *>(EXE_ADDRESS(0x005DC41C));
        ring->tail = 0;
        ring->head = 0;
        ring->savedHead = 0;
        ring->capacity = 0x400;

        void *elementBlock = game_new(0x8004);
        msvc6::UnwindGuard guardElements([&elementBlock] {
            if (elementBlock)
                game_delete(elementBlock);
        });
        if (elementBlock) {
            /* the block starts with the element count (0x400); the elements follow it */
            *static_cast<uint32_t *>(elementBlock) = 0x400;
            void *const elements = static_cast<uint8_t *>(elementBlock) + 4;
            void *const elementDtor = IAT_PTR(EXE_ADDRESS(0x005C109C));
            msvc6::EhVectorConstructorIterator(elements, 0x20, 0x400,
                                               reinterpret_cast<ThisCallProc>(EXE_ADDRESS(0x004E73E0)),
                                               reinterpret_cast<ThisCallProc>(elementDtor));
            ringBuffer = elements;
        }
        ring->owned14 = ringBuffer;
        guardElements.Dismiss();

        /* the secondary vtable at +0x18 (0x5DC3F0) and the primary vtable of the whole object (0x5DC3FC) */
        *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(blockE) + 0x18) = reinterpret_cast<void *>(EXE_ADDRESS(0x005DC3F0));
        ring->vtable = reinterpret_cast<void *>(EXE_ADDRESS(0x005DC3FC));
    }
    /* the object is owned by CStateGame from here on (CStateGame::Current()->+0xB0) */
    *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(Current()) + 0xB0) = blockE;
    guardE.Dismiss();

    S4R_CGameSettings_SetupPlayers_4E5390();
    ::game::statistics::CStatistic::Instance().ResetAll();
    S4R_ClearTables4B12F0();
    ::game::CPlayerManager::InitPlayerBlocks();

    ::game::CGameSettings *settings = ::game::CGameSettings::Current();
    if (settings->m_isSavegame) {
        if (!S4R_ReadSave(&settings->m_savePath))
            return false;
    } else {
        /* a new game: the map and its scripts, the resources, the eco sectors and the statistics */
        ::game::CGameType *const type = ::game::CGameType::Current();
        const bool withFlag = type->IsType3() || type->IsType4();
        S4R_LoadMapAndScripts_4E6360(&settings->m_mapFile, withFlag ? 1u : 0u);
        S4R_StartResourceLoop_4B2800(settings);
        ::game::ecosector::CEcoSectorManager::Instance().UpdateBases();
        ::game::ecosector::CEcoSectorManager::Instance().CallEachSlot();
        ::game::statistics::CStatistic::Instance().CopyPlayerTables();
    }

    S4R_CAIMain_SelectPlayerRows_4E6500();
    const uint8_t localIndex = static_cast<uint8_t>(::game::CGameSettings::FindLocalPlayerIndex());
    settings = ::game::CGameSettings::Current();
    if (settings->m_localPlayerIndex == 0xFF)
        settings->m_localPlayerIndex = localIndex;

    S4R_CGameScriptManager_Start(::game::script::CGameScriptManager::OfGameRun());
    ::game::animals::CAnimalManager::Instance().Initialise();
    ::GameRunFlags::Byte7B8B64() = 1;
    return true;
}

} // namespace ::game::states::game

/* hook entry of 0x4E4710 (cdecl, no arguments; the result is in al) */
bool CC_CDECL S4R_CStateGame_InitGameRun(void)
{
    const bool result = ::game::states::game::CStateGame::InitGameRun();
    S4R_NO_TAIL_JUMP();
    return result;
}

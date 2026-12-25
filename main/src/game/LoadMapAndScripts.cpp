/* game/LoadMapAndScripts.cpp - 0x4E6360 (cdecl, name and flag on the stack, plain ret; returns true; the name is a guess).
 *
 * The original, in order:
 *   1. the file manager at 0x65D6D0 (CStateEndStatistic::Obj65D6D0) gets slot 8 (IsSave(name, NULL)). A savegame: the map is
 *      its slot 3 object (not owned). Otherwise a new 0x47C block (operator new), the constructor (0x403810, flag 0), and
 *      Open(name, mode 1, check 1). The block is owned from here on.
 *   2. 0x4E7240(map) (a probe of chunk 1; its result is not used), 0x402790(map, 0x0D, the dword at +0x28 of the current
 *      CStateGame), WalkTables::Initialize (0x525CE0).
 *   3. the chunk loaders: buildings (0x426AD0 on 0x6E4F80, id 8), settlers (0x457220 on 0x72C450, id 7), piles (0x41B940 on
 *      0x68CF60, id 9).
 *   4. the script text is chunk 0x10 of the map (FindChunk, id 0x10, a 0). Its length is strlen; a text shorter than 4
 *      bytes is dropped. The file name is the map name of the current settings (CGameSettings +0x10, or "" when empty).
 *      The script manager (0x7792A0) runs LoadScript(text, len, file, flag & 0xFF).
 *   5. ReleaseChunk(0x10, 0) on the map. An owned map is deleted (its deleting destructor, slot 0, with 1).
 *   6. the AI manager (0x65F01C) gets slot 3 (no arguments). The save value at 0x7D8940 is 0 when the settings are a
 *      campaign map with a campaign value below 11, else 0x10.
 *
 * Exception frame: the original has one unwind action, for the block while the constructor runs (state 0). It frees the
 * block with operator delete and does not run a destructor. Nothing else is guarded. This port keeps that with a guard
 * that is dismissed after the constructor.
 */
#include "s4.h"
#include "UnwindGuard.hpp"
#include "msvc6_string.h"
#include "game/LoadMapAndScripts.hpp"
#include "game/LoadMapCellMaps.hpp"
#include "game/BuildingListsChunkRecords.hpp"
#include "game/CGameSettings.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/simulation/CSettlers_LoadRecords.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "game/states/CStateGame.hpp"
#include "io/CMapFile.hpp"

namespace {

/* VFUNC takes the slot index (the byte offset divided by 4) */
constexpr int kFileManagerIsSaveSlot = 8;   /* byte offset 0x20: IsSave(name, out), thiscall, two arguments, bool */
constexpr int kFileManagerMapSlot = 3;      /* byte offset 0x0C: the map object, thiscall, no arguments */
constexpr int kAIManagerSlot = 3;           /* byte offset 0x0C of the AI manager (name not known): thiscall, no arguments */
constexpr int kMapDeleteSlot = 0;           /* the map's deleting destructor, called with 1 */

constexpr uint32_t kMapFileBlockSize = 0x47C;   /* the operator new size of the map object */
constexpr uint32_t kScriptChunkId = 0x10;       /* the chunk of the map that holds the script text */
constexpr uint32_t kMinScriptLength = 4;        /* a shorter script text is dropped */
constexpr uint32_t kStateGameValueOffset = 0x28; /* the dword at +0x28 of the current CStateGame (not named) */

using FileManagerIsSaveFn = uint8_t (CC_THISCALL *)(void *self, const msvc6::MsvcString *name, void *out);
using FileManagerMapFn = io::CMapFile *(CC_THISCALL *)(void *self);
using AIManagerNoArgFn = void (CC_THISCALL *)(void *self);
using MapDeleteFn = void (CC_THISCALL *)(void *self, uint32_t deleting);

} // namespace

/* 0x4E7240 (cdecl, one stack argument: the map; ret 0; returns true in al). Probes chunk 1: FindChunk(1, 0, &extra, 0)
 * and ReleaseChunk(1, 0). The original's out slot for extra is its own argument; it is never read again, so a local is used. */
bool CC_CDECL S4R_MapProbeChunk1_4E7240(io::CMapFile *map)
{
    constexpr uint32_t kProbeChunkId = 1;
    uint32_t extra = 0;
    S4R_CMapFile_FindChunk(map, kProbeChunkId, 0, &extra, nullptr);
    S4R_CMapFile_ReleaseChunk(map, kProbeChunkId, 0);
    return true;
}

/* 0x4E6360 (cdecl, name and flag on the stack, ret 0; returns true in al) */
bool CC_CDECL S4R_LoadMapAndScripts_4E6360(const msvc6::MsvcString *name, uint32_t flag)
{
    void *const fileManager = ::game::states::menus::CStateEndStatistic::Obj65D6D0();
    io::CMapFile *map = nullptr;
    bool owned = false;

    if (((FileManagerIsSaveFn)VFUNC(fileManager, kFileManagerIsSaveSlot))(fileManager, name, nullptr)) {
        map = ((FileManagerMapFn)VFUNC(fileManager, kFileManagerMapSlot))(fileManager);
    } else {
        io::CMapFile *block = static_cast<io::CMapFile *>(msvc6::OperatorNew(kMapFileBlockSize));
        {
            /* state 0 of the original: a throw in the constructor frees the block (no destructor) */
            msvc6::UnwindGuard onCtorThrow([block] { msvc6::OperatorDelete(block); });
            map = block ? S4R_CMapFile_ctor(block, 0) : nullptr;
            onCtorThrow.Dismiss();
        }
        owned = true;
        S4R_CMapFile_Open(map, name, 1, 1);
    }

    S4R_MapProbeChunk1_4E7240(map);
    const uint32_t stateGameValue = *reinterpret_cast<const uint32_t *>(
        reinterpret_cast<const char *>(::game::states::game::CStateGame::Current()) + kStateGameValueOffset);
    S4R_LoadMapCellMaps_402790(map, 0x0D, static_cast<int32_t>(stateGameValue));
    ::game::movement::WalkTables::Initialize();

    S4R_CBuildingLists_LoadChunkRecords426AD0(&::game::buildings::CBuildingLists::Instance(), map, 8);
    S4R_CSettlers_LoadRecords(&::game::simulation::CSettlers::Instance(), map, 7);
    S4R_CPileManager_LoadStartPiles(::game::simulation::CPileManager::Instance(), map, 9);

    /* the script text: the chunk's pointer, its length by strlen; a short text is dropped (text and length become 0) */
    uint32_t chunkCount = 0;
    const char *text = reinterpret_cast<const char *>(S4R_CMapFile_FindChunk(map, kScriptChunkId, 0, &chunkCount, nullptr));
    uint32_t textLength = 0;
    if (text) {
        while (text[textLength] != '\0')
            ++textLength;
        if (textLength < kMinScriptLength) {
            text = nullptr;
            textLength = 0;
        }
    }

    const char *fileName = ::game::CGameSettings::Current()->m_mapFile.CStr();
    ::game::script::CGameScriptManager::OfGameRun()->LoadScript(text, textLength, fileName, (flag & 0xFF) != 0);

    S4R_CMapFile_ReleaseChunk(map, kScriptChunkId, 0);
    if (owned && map)
        ((MapDeleteFn)VFUNC(map, kMapDeleteSlot))(map, 1);

    void *const aiManager = ::game::ai::CAIMain::Current();
    ((AIManagerNoArgFn)VFUNC(aiManager, kAIManagerSlot))(aiManager);

    const ::game::CGameSettings *settings = ::game::CGameSettings::Current();
    ::game::ai::CAIMain::SaveValue() = (settings->m_campaignMap != 0 && settings->m_campaign < 11) ? 0u : 0x10u;
    return true;
}

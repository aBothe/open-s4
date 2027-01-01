/*
 * SaveGameWriter.cpp - the game's side of a save's chunk file (see SaveGameWriter.hpp). The chunk writers are in
 * io/CMapFile_Chunks.cpp; the parts are in their own files (CGameChunkGeneral.cpp, SaveAnimals.cpp, ...), and
 * the free functions below are the hook entry points of the original's section and object writers and of the
 * CURRENT and WORLD parts.
 */
#include "game/net/CGameHost.hpp"
#include "game/net/CMessageStacks.hpp"
#include "game/map/TileRecord.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/CGameSettings.hpp"
#include "util/SAppGlobals.hpp"
#include "game/map/Landscape.hpp"
#include "game/movement/WalkTables.hpp"
#include "util/TSparseMapU8.hpp"
#include "util/GameHeap.hpp"
#include "game/savegame/SaveGameWriter.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IGfxEngine.hpp"

#include "game/savegame/CGameChunkGeneral.hpp"
#include "io/CMapFile.hpp"
#include "game/savegame/GeneralEntry.hpp"
#include "game/CGameType.hpp"
#include "game/net/CNetGame.hpp"
#include "game/CPlayerManager.hpp"
#include "game/states/CStateGame.hpp"
#include "CLogicRingBuffer.hpp"
#include "config/CConfigManager.hpp"
#include "BBSupportImports.h"
#include "game/RaceKind.hpp"
#include "engine/GuiDialog.hpp"

using msvc6::MsvcString;

namespace game {
namespace savegame {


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
    if (ProgressTotal() < 1)
        ProgressTotal() = 1;
    ProgressDone() = ProgressDone() + 1;
    if (ProgressDone() < 0)
        ProgressDone() = 0;
    else if (ProgressTotal() < ProgressDone())
        ProgressDone() = ProgressTotal();
    SetProgress((ProgressDone() * 100) / ProgressTotal());
}

/* 0x55E400 (cdecl, one argument: the percent; ret 0): the save's progress bar, dialog 0x21, control 0x39F. A positive value
   shows the bar and sets its slider to the value; 0 or less hides it. Then the GUI is rendered, the frame is rendered with no
   flags and shown. The listing reads the engine globals again for each call. The name is a guess from the use. */
void SaveGameWriter::SetProgress(int32_t percent)
{
    const engine::GuiDialog kDialog = engine::GuiDialog::Dialog21;
    const int kBar    = 0x39F;
    if (percent > 0) {
        engine::IGuiEngine::Current()->SetControlVisibility(kDialog, kBar, true);
        engine::IGuiEngine::Current()->SetSliderPosition(kDialog, kBar, percent);
    } else {
        engine::IGuiEngine::Current()->SetControlVisibility(kDialog, kBar, false);
    }
    engine::IGuiEngine::Current()->RenderGui();
    engine::IGfxEngine::Current()->RenderFrame(false, false);
    engine::IGfxEngine::Current()->ShowFrame();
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
    io::ISaveChunkObject *const ring = game::states::game::CStateGame::Current()->LogicRing(); /* null stays null */
    file_->WriteObjectChunk(0x84, 0, ring, 0);
    return true;
}

/* 0x4025C0: the WORLD part. The map's cells (size * size) get a flag buffer: the owning player of a TileRecord
 * picked by a word of the list at 0x681DFC for each of the list's entries (the
 * rest stays zero). Then the chunks: the flags (0xD2), and the arrays at 0x6829A0 (dwords per cell, chunk 0xC8),
 * 0x681CF0 (bytes, 0xCD), 0x681E08 (words, 0xCA), 0x6829A4 (words, 0xC9), 0x681E0C (bytes, 0xCF), 0x681E04
 * (bytes, 0xD1); a null array is skipped. The object at 0x681CEC writes its part last (its Save with the file and
 * the chunk id 0xCC, a thiscall). The original's cleanup frame frees the flag buffer when an exception passes
 * through; this rebuild does not, so it leaks on a failed write (as WriteObjectChunk does). */
bool SaveGameWriter::SaveWorld()
{
    unsigned size  = (unsigned)game::map::Landscape::Get().Size();
    unsigned cells = size * size;
    unsigned char *flags = util::NewBytes<unsigned char>(cells);
    memset(flags, 0, cells);
    int count = game::movement::WalkTables::CellLimit();
    const unsigned short *list = game::map::Landscape::Get().TileIds();
    for (int i = 0; i < count; i++)
        flags[i] = ::game::map::TileRecord::At(list[i]).OwningPlayer();
    if (flags)
        file_->WriteChunk(0xD2, 0, cells, flags, 0);
    if (flags)
        game_delete(flags);

    void *arr;
    if ((arr = game::map::Landscape::Get().Bytes()) != 0)
        file_->WriteChunk(0xC8, 0, cells * 4, arr, 0);
    if ((arr = game::map::Landscape::Get().CellFlags()) != 0)
        file_->WriteChunk(0xCD, 0, cells, arr, 0);
    if ((arr = ::game::map::Landscape::Get().CellWords()) != 0)
        file_->WriteChunk(0xCA, 0, cells * 2, arr, 0);
    if ((arr = ::game::map::Landscape::Get().ObjectStore()) != 0)
        file_->WriteChunk(0xC9, 0, cells * 2, arr, 0);
    if ((arr = game::map::Landscape::Get().LevelBytes()) != 0)
        file_->WriteChunk(0xCF, 0, cells, arr, 0);
    if ((arr = game::map::Landscape::Get().StepFlags()) != 0)
        file_->WriteChunk(0xD1, 0, cells, arr, 0);

    util::TSparseMapU8 *obj = util::TSparseMapU8::IconLayer();
    obj->Save(file_, 0xCC); /* slot 1 */
    return true;
}



static void CopyNarrow(char *dst, unsigned cap, const char *src)
{
    if (!src)
        src = "";
    unsigned n = 0;
    while (src[n] != 0)
        n++;
    if (n > cap)
        n = cap;
    for (unsigned i = 0; i < n; i++)
        dst[i] = src[i];
}

static void CopyWide(wchar_t *dst, unsigned cap, const wchar_t *src)
{
    if (!src)
        src = L"";
    unsigned n = 0;
    while (src[n] != 0)
        n++;
    if (n > cap - 1)
        n = cap - 1;
    for (unsigned i = 0; i < n; i++)
        dst[i] = src[i];
    dst[n] = 0;
}

/* 0x4E6E90: the GENERAL chunk: the object is filled from the settings and the globals, its checksum is computed, and the chunk 0x82 is written */
void SaveGameWriter::SaveGeneral()
{
    CGameChunkGeneral obj;
    obj.ClearFields();
    const game::CGameSettings *settings = game::CGameSettings::Current();
    const game::CGameType *gameType = game::CGameType::Current();

    /* the date, taken into the object's date field (26 bytes) */
    MsvcString date;
    S4R_DateString(&date, ::config::CConfigManager::Language() == 1);
    CopyNarrow(obj.date, sizeof obj.date, date.CStr());
    date.Free();

    /* the flags: the game kind, the players and the add-ons */
    uint32_t flags = 8;
    if (settings->m_campaignMap) {
        int32_t v = settings->m_campaign;
        if (v >= 5) {
            if (v < 0x0B)
                flags = 0x10008;
            else if (v < 0x11)
                flags = 0x20008;
            else if (v < 0x15)
                flags = 0x400008;
            else if (v < 0x19)
                flags = 0x800008;
        }
    }
    int32_t n = game::CPlayerManager::NumPlayers();
    if (1 < n) {
        int i = 1;
        do {
            if (game::IsRace(game::CPlayerManager::Info(i).race, game::RaceKind::Trojans)) {
                flags |= 0x40000;
                break;
            }
            i++;
        } while (i < n);
    }
    if (settings->m_4af)
        flags |= 0x80000;
    if (settings->m_4b0)
        flags |= 0x100000;
    if (settings->m_4b1)
        flags |= 0x200000;
    obj.flags = flags;

    obj.campaign = settings->m_campaign;
    obj.mission = settings->m_mission;
    obj.kind = settings->m_gameMode;
    obj.f14 = util::SAppGlobals::VersionMajor();
    obj.f18 = util::SAppGlobals::VersionMinor();
    obj.f1c = util::SAppGlobals::VersionBuild();
    obj.f20 = gameType->mapSize;

    CopyWide(obj.name, 32, reinterpret_cast<const wchar_t *>(settings->m_name.ptr));
    CopyNarrow(obj.text, sizeof obj.text, settings->m_mapFile.ptr);
    obj.f180 = settings->m_sessionPlayerCount;
    obj.count = (uint32_t)n;

    for (int k = 0; k < 8; k++) {
        GeneralEntry *e = &obj.entries[k];
        e->tag = settings->m_playerType[k];
        CopyWide(e->text, 32, reinterpret_cast<const wchar_t *>(settings->m_playerName[k].ptr));
        e->d44 = settings->m_slot[k];
        e->d48 = settings->m_startX[k];
        e->d4c = settings->m_startY[k];
        e->b50 = static_cast<uint8_t>(settings->m_team[k]);
    }

    obj.f428 = settings->m_dbGameId;
    obj.f84c = settings->timeDelayMs;
    /* 0x4E6FD8-0x4E6FF9: the getter 0x57A2E0 (mov eax,[ecx+0x14]; mov eax,[eax+0x654]) is called with ECX =
     * [g_pNetGame+8] (the CGameHost), not with the game type object */
    obj.f848 = game::net::CNetGame::Current()->host->stacks->tick654;
    obj.f838 = gameType->settingsFlag34 == 0 ? 0xFFFFFFFFu : static_cast<uint32_t>(gameType->settingsInt38);
    obj.b83c = settings->m_localPlayerIndex;
    obj.b83d = settings->isHost;
    obj.b844 = settings->m_usePlayerName2;
    *(uint32_t *)&obj.misc82d[0] = settings->m_2d4;
    *(uint16_t *)&obj.misc82d[4] = settings->m_2d8;
    obj.misc82d[6] = settings->m_2da;
    obj.b834 = settings->m_30c;
    obj.b82c = 7;
    obj.f850 = gameType->random.seed;
    obj.f854 = gameType->random.counter;
    CopyNarrow(obj.dir, sizeof obj.dir, ::game::savegame::SaveGameWriter::Dialog23ExtraText());

    S4R_CGameChunkGeneral_Crc(&obj);
    file_->WriteObjectChunk(0x82, 0, &obj, 0);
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

void CC_CDECL S4R_SaveGeneral(io::CMapFile *f)
{
    game::savegame::SaveGameWriter(f).SaveGeneral();
}

void CC_CDECL S4R_SaveGameWriter_SetProgress(int32_t percent)
{
    game::savegame::SaveGameWriter::SetProgress(percent);
    S4R_NO_TAIL_JUMP();
}

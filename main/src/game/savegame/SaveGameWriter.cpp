/*
 * SaveGameWriter.cpp - the game's side of a save's chunk file (see SaveGameWriter.hpp). The chunk writers are in
 * io/CMapFile_Chunks.cpp; the parts are in their own files (CGameChunkGeneral.cpp, SaveAnimals.cpp, ...), and
 * the free functions below are the hook entry points of the original's section and object writers and of the
 * CURRENT and WORLD parts.
 */
#include "engine/ExeImage.hpp"
#include "game/map/TileRecord.hpp"
#include "s4.h"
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
#include "config/CConfigManager.hpp"
#include "BBSupportImports.h"
#include "game/RaceKind.hpp"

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
    const int kDialog = 0x21;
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
    char *p = reinterpret_cast<char *>(game::states::game::CStateGame::Current());
    char *q = *(char **)(p + 0xB0);
    file_->WriteObjectChunk(0x84, 0, q ? q + 0x18 : 0, 0);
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
    ((void (CC_THISCALL *)(void *, io::CMapFile *, unsigned))VFUNC(obj, 1))(obj, file_, 0xCC);
    return true;
}


#define GF(T, off) (*(T *)(G + (off)))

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
    memset(&obj, 0, sizeof obj);
    obj.vptr = (const void *)EXE_ADDRESS(0x005D91B0);
    char *G = reinterpret_cast<char *>(game::CGameSettings::Current());
    const char *A = reinterpret_cast<const char *>(game::CGameType::Current());

    /* the date, taken into the object's date field (26 bytes) */
    MsvcString date;
    S4R_DateString(&date, ::config::CConfigManager::Language() == 1);
    CopyNarrow(obj.date, sizeof obj.date, date.CStr());
    date.Free();

    /* the flags: the game kind, the players and the add-ons */
    uint32_t flags = 8;
    if (GF(uint8_t, 0x361)) {
        int32_t v = GF(int32_t, 0x2B4);
        if (v >= 5) {
            if (v < 0x0B)
                flags = 0x10008;
            else if (v < 0x11)
                flags = 0x20008;
            else if (v < 0x15)
                flags = 0x400008;
            /* 2.50.1508 has no flag for 0x15..0x18 (it keeps 8 there) */
            else if (v < 0x19 && engine::RunningExeBuild() == engine::ExeBuild::Reference)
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
    if (GF(uint8_t, 0x4AF))
        flags |= 0x80000;
    if (GF(uint8_t, 0x4B0))
        flags |= 0x100000;
    if (GF(uint8_t, 0x4B1))
        flags |= 0x200000;
    obj.flags = flags;

    obj.f08 = GF(uint32_t, 0x2B4);
    obj.f0c = GF(uint32_t, 0x2B8);
    obj.f10 = GF(uint32_t, 0x290);
    obj.f14 = util::SAppGlobals::VersionMajor();
    obj.f18 = util::SAppGlobals::VersionMinor();
    obj.f1c = util::SAppGlobals::VersionBuild();
    obj.f20 = *(const uint32_t *)(A + 8);

    CopyWide(obj.name, 32, GF(const wchar_t *, 0x04));
    CopyNarrow(obj.text, sizeof obj.text, GF(const char *, 0x14));
    obj.f180 = GF(uint32_t, 0x58);
    obj.count = (uint32_t)n;

    for (int k = 0; k < 8; k++) {
        GeneralEntry *e = &obj.entries[k];
        e->tag = *(const uint32_t *)(G + 0x5C + 4 * k);
        CopyWide(e->text, 32, *(const wchar_t *const *)(G + 0x384 + 0x10 * k));
        e->d44 = *(const uint32_t *)(G + 0x134 + 4 * k);
        e->d48 = *(const uint32_t *)(G + 0xEC + 4 * k);
        e->d4c = *(const uint32_t *)(G + 0x110 + 4 * k);
        e->b50 = *(const uint8_t *)(G + 0x80 + 4 * k);
    }

    obj.f428 = GF(uint32_t, 0x4A0);
    obj.f84c = GF(uint32_t, 0x27C);
    /* 0x4E6FD8-0x4E6FF9: the getter 0x57A2E0 (mov eax,[ecx+0x14]; mov eax,[eax+0x654]) is called with ECX =
     * [g_pNetGame+8] (the CGameHost), not with the game type object */
    const char *netGame = reinterpret_cast<const char *>(game::net::CNetGame::Current());
    const char *host = *(const char *const *)(netGame + 8);
    obj.f848 = *(const uint32_t *)(*(const char *const *)(host + 0x14) + 0x654);
    obj.f838 = A[0x34] == 0 ? 0xFFFFFFFFu : *(const uint32_t *)(A + 0x38);
    obj.b83c = GF(uint8_t, 0x4A5);
    obj.b83d = GF(uint8_t, 0x4A6);
    obj.b844 = GF(uint8_t, 0x4AC);
    *(uint32_t *)&obj.misc82d[0] = GF(uint32_t, 0x2D4);
    *(uint16_t *)&obj.misc82d[4] = GF(uint16_t, 0x2D8);
    obj.misc82d[6] = GF(uint8_t, 0x2DA);
    obj.b834 = GF(uint8_t, 0x30C);
    obj.b82c = 7;
    obj.f850 = *(const uint32_t *)(A + 0x2C);
    obj.f854 = *(const uint32_t *)(A + 0x30);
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

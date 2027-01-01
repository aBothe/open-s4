/**
 * @file SaveList.cpp
 * @brief -
 * @details
 *   the list of the saves (Save\*.exe whose header matches the kind, in the table at 0x7B6618), used by "Load Game
 */

/*
 * SaveList.cpp - the list of the saves (Save\*.exe whose header matches the kind, in the table at 0x7B6618), used by "Load Game" and the in-game save dialog
 */
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "util/GameHeap.hpp"
#include "addons/CMissionCD.hpp"
#include "game/savegame/LoadStateCommon.hpp"

#include "addons/IExtraCD.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/savegame/CStateLoadGame.hpp"
#include "io/CMapFile.hpp"
#include "game/map/CMapHeader.hpp"
#include "game/savegame/CGameChunkGeneral.hpp"
#include "game/savegame/SaveEntry.hpp"
#include "game/savegame/MsvcFindData.hpp"
#include "msvc6_crt.h"
#include "engine/GuiDialog.hpp"
#include "util/BoundedText.hpp"

using addons::IExtraCD;
using engine::IGuiEngine;
using game::states::menus::SaveEntry;
using game::savegame::CGameChunkGeneral;
using msvc6::CatchAllFrame;
using msvc6::MsvcFindData;
using msvc6::MsvcString;


/* the chunk file of the save (BaseLib, as in CSavegame.cpp) */
namespace game::savegame {
struct SaveHeaderLocals {
    alignas(8) uint8_t file[CHUNKFILE_SIZE];
    MsvcString         path;
    volatile bool      pathAlive;
    CGameChunkGeneral  header;
};
}

using game::savegame::SaveHeaderLocals;

/* the body of the try block of 0x4cb600 */
static __attribute__((noinline)) bool ReadSaveHeaderTry(SaveHeaderLocals *l, const char *path, int saveType,
                                                        MsvcString *text)
{
    l->path.Init(path);
    l->pathAlive = true;
    S4R_CMapFile_Open(CHUNKFILE(l->file), &l->path, 1, 0);
    l->pathAlive = false;
    l->path.Free();
    if (!S4R_MapAddOnsAvailable(l->file, &l->header)) {
        S4R_CMapFile_Close(CHUNKFILE(l->file));
        return false;
    }
    S4R_CMapFile_Close(CHUNKFILE(l->file));
    text->Assign(l->header.date);

    const CGameChunkGeneral &h = l->header;
    switch (saveType) {
    case 1:
    case 2:
    case 4:
        /* campaign 1: random map saves of earlier rebuild builds (SaveLoader.cpp loads them as 0) */
        return h.kind == saveType && (h.campaign == 0 || h.campaign == 1);
    case 3:
        if (h.campaign < 5 || h.campaign > 10)
            return h.kind == saveType;
        return h.kind == saveType && addons::CMissionCD::Current()->IsAvailable();
    default:
        return false;
    }
}

/* 0x4cb600 - read the header of a save: its text, and whether it is of the kind asked for. Any
   exception (a file that cannot be opened or read) makes the result false. */
bool CC_CDECL S4R_ReadSaveHeader(const char *path, int saveType, int, MsvcString *text)
{
    if (!path)
        return false;
    SaveHeaderLocals l;
    S4R_CMapFile_ctor(CHUNKFILE(l.file), 0);
    bool                   ok;
    volatile CatchAllFrame frame;
    if (CATCH_ALL_TRY(frame)) {
        ok = ReadSaveHeaderTry(&l, path, saveType, text);
        CatchAll_End(frame);
    } else {
        /* catch (...): the original destroys the path while unwinding, then closes the file */
        if (l.pathAlive)
            l.path.Free();
        S4R_CMapFile_Close(CHUNKFILE(l.file));
        ok = false;
    }
    S4R_CMapFile_dtor(CHUNKFILE(l.file));
    return ok;
}

/* 0x4cb560 - ~SaveEntry */
void CC_THISCALL S4R_SaveEntry_dtor(game::states::menus::SaveEntry *self)
{
    self->text.Free();
    self->name.Free();
    self->file.Free();
}

/* 0x4cb520 - free the entries of the list (the count is left as it is) */
void CC_CDECL S4R_FreeSaveList()
{
    for (int i = 0; i < game::states::menus::SaveListGlobals::Instance().count; i++) {
        game::states::menus::SaveEntry *e = game::states::menus::CStateLoadGame::SaveTable()[i];
        if (e) {
            S4R_SaveEntry_dtor(e);
            util::Free(e);
            game::states::menus::CStateLoadGame::SaveTable()[i] = NULL;
        }
    }
}

/* 0x4cb080 - build the list of the saves Save\*.exe of the game kind `saveType`. The chosen name
   starts empty, or as the map of a running network game. */
void CC_CDECL S4R_BuildSaveList(int saveType, int subType, int)
{
    S4R_FreeSaveList();
    game::states::menus::SaveListGlobals::Instance().saveName.Assign(engine::IGuiEngine::EmptyText());
    if (game::CGameSettings::Current()) {
        game::states::menus::SaveListGlobals::Instance().isNetGame = game::CGameSettings::Current()->m_gameMode == 2;
        if (game::CGameSettings::Current()->m_gameMode == 2) {
            MsvcString map;
            map.InitEmpty();
            map.Assign(game::CGameSettings::Current()->m_mapFile);
            game::states::menus::SaveListGlobals::Instance().saveName.Assign(map);
            map.Free();
        }
    }

    int        count = 0;
    MsvcString pattern;
    pattern.Init("Save");
    Append(pattern, "\\*");
    Append(pattern, ".exe");
    MsvcFindData fd;
    intptr_t     search = crt_findfirst(pattern.CStr(), &fd);
    if (search != -1) {
        game::states::menus::SaveEntry **slot = game::states::menus::CStateLoadGame::SaveTable();
        do {
            MsvcString path;
            path.Init("Save");
            Append(path, "\\");
            Append(path, fd.name);
            MsvcString text;
            text.InitEmpty();
            if (S4R_ReadSaveHeader(path.CStr(), saveType, subType, &text)) {
                game::states::menus::SaveEntry *e = util::Alloc<game::states::menus::SaveEntry>();
                if (e) {
                    e->file.InitEmpty();
                    e->name.InitEmpty();
                    e->text.InitEmpty();
                }
                /* bug of the original kept: no test against the 1000 entries of the table, and a
                   failed new is used as it is */
                *slot = e;
                e->file.Assign(fd.name);
                char name[260];
                util::CopyText(name, fd.name);
                if (unsigned char *ext = crt_mbsstr((unsigned char *)name, (const unsigned char *)".exe"))
                    *ext = 0;
                e->name.Assign(name);
                e->text.Assign(text);
                slot++;
                count++;
            }
            text.Free();
            path.Free();
        } while (crt_findnext(search, &fd) != -1);
        /* bug of the original kept: the search handle is never closed (_findclose) */
    }
    game::states::menus::SaveListGlobals::Instance().count = count;
    game::states::menus::SaveListGlobals::Instance().list  = ::game::states::menus::CStateLoadGame::SaveTable();
    pattern.Free();
}


/* 0x55e480: the row of the save list at `row` (plus the scroll) was chosen in the in-game save dialog: its name
   goes to the label (control 0x392 of dialog 0x21), becomes the chosen name g_saveName, and the OK control (0x390)
   is enabled. Nothing happens in a network game or for a row beyond the list. */
void CC_CDECL S4R_SelectSaveRow(int row)
{
    if (game::states::menus::SaveListGlobals::Instance().isNetGame)
        return;
    int i = ::game::savegame::LoadMenuGlobals::DialogScroll() + row;
    if (i >= game::states::menus::SaveListGlobals::Instance().count)
        return;
    const char *text = game::states::menus::SaveListGlobals::Instance().list[i]->name.ptr;
    if (!text)
        text = msvc6::MsvcString::Nullstr();
    engine::IGuiEngine::Current()->SetText(engine::GuiDialog::Dialog21, 0x392, text);
    /* the original's inline std::string assign: the same value (the buffer may differ) */
    game::states::menus::SaveListGlobals::Instance().saveName.Assign(text);
    engine::IGuiEngine::Current()->EnableControl(engine::GuiDialog::Dialog21, 0x390, true);
}

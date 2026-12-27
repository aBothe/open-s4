/**
 * @file CStateGame_GuiSet.cpp
 * @brief CStateGame: loads the GUI set of the local player's race and builds the in-game GUI (0x4C6150, thiscall, ret 0)
 * @details
 *   The listing, in order:
 *   1. If the GUI engine (0xA32A0C) exists, ReleaseGuiObjects (0x4C6430).
 *   2. The start screens' GUI set (0x7B875C), if any, is deleted and cleared.
 *   3. A BaseLib CFileEx is constructed on the stack (inlined in the original) and its file is opened in mode 6 with the GUI set of
 *      the local player's race: the race at +4 of the player record (0x7D19B0 + 0x30 * player). 1 is Vikings, 2 Mayas, 4 Trojans,
 *      any other race Romans.
 *   4. The GUI set is read into a block of the file's size (game_new), which becomes the start screens' GUI set (0x7B875C); the
 *      file is closed.
 *   5. SetupGui (0x4C6F10) builds the GUI with the block. When it fails, the message "Error initializing User Interface!" is shown
 *      and the program exits with code 0.
 *   6. The GUI engine's tooltips are enabled with the extended tooltip option (the options' +0x12C field).
 *   7. The CFileEx is destroyed (inlined destructor, FileEx_Destruct). While an exception passes, the same destructor runs
 *      (msvc6::UnwindGuard), as the original's EH frame does.
 */

/* CStateGame_GuiSet.cpp - CStateGame::LoadRaceGuiSet, the race's GUI set and the in-game GUI */
#include "s4.h"
#include "UnwindGuard.hpp"
#include "addons/CGoldPlusCompatibility.hpp"
#include "addons/SStartScreens.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/states/CStateGame.hpp"
#include "io/CFileEx.hpp"
#include "util/GameHeap.hpp"
#include "util/MessageBox.hpp"
#include "util/SAppGlobals.hpp"

namespace game::states::game {

namespace {
/* the GUI set file of a race (CPlayerInfo::race): 1 Vikings, 2 Mayas, 4 Trojans; the other races use the Romans' set */
const char *RaceGuiSetFile(int race)
{
    switch (race) {
    case 1:
        return "Menu\\GUISetVikings.DAT";
    case 2:
        return "Menu\\GUISetMayas.DAT";
    case 4:
        return "Menu\\GUISetTrojans.DAT";
    default:
        return "Menu\\GUISetRomans.DAT";
    }
}
} /* namespace */

/* 0x4C6150 (thiscall, no argument; ret 0): the GUI set of the local player's race, then the in-game GUI (see the header) */
void CStateGame::LoadRaceGuiSet()
{
    if (::engine::IGuiEngine::Current() != nullptr)
        ReleaseGuiObjects();
    if (::addons::SStartScreens::GuiSet() != nullptr) {
        game_delete(::addons::SStartScreens::GuiSet());
        ::addons::SStartScreens::GuiSet() = nullptr;
    }

    io::CFileEx f;
    FileEx_Construct(&f);
    msvc6::UnwindGuard fileGuard([&f] { FileEx_Destruct(&f); }); /* the unwind action of the original's frame */

    const int race = ::game::CPlayerManager::Info(::game::CPlayerManager::LocalPlayer()).race;
    S4R_CFileEx_OpenC(FileEx_Base(&f), RaceGuiSetFile(race), 6, false, FILEEX_H, 0x5C);
    ::addons::SStartScreens::GuiSet() = game_new(S4R_CFileEx_GetSize(&f));
    S4R_CFileEx_Read(FileEx_Base(&f), ::addons::SStartScreens::GuiSet(), 1, S4R_CFileEx_GetSize(&f), FILEEX_H, 0x6E);
    S4R_CFileEx_Close(FileEx_Base(&f), FILEEX_H, 0x92);
    ::addons::CGoldPlusCompatibility::AdaptRaceGuiSet(::addons::SStartScreens::GuiSet()); /* not in the original */

    if (!SetupGui(::addons::SStartScreens::GuiSet())) {
        util::ShowMessage(util::SAppGlobals::MainWindow(), "Error initializing User Interface!\nFehler beim Erstellen des User Interfaces!",
                          "S4", MB_ICONWARNING);
        crt_exit(0);
    }
    ::engine::IGuiEngine::Current()->EnableTooltipsExt(Options()->extendedTooltip != 0);

    FileEx_Destruct(&f);
    fileGuard.Dismiss();
}

} /* namespace game::states::game */

/* 0x4c6150 (hook entry; thiscall, no argument, ret 0) */
void CC_THISCALL S4R_CStateGame_LoadRaceGuiSet(::game::states::game::CStateGame *self)
{
    self->LoadRaceGuiSet();
    S4R_NO_TAIL_JUMP();
}

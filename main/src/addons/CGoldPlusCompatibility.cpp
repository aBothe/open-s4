/* CGoldPlusCompatibility.cpp - CGoldPlusCompatibility (CGoldPlusCompatibility.hpp): renumbers the GUI control ids of the
 * older game.lib. The older data is recognised by its content, not by a checksum of the file, so that other languages
 * of it are recognised too: the main menu (dialog 0 of the start screens) has no Mission CD 3 button. */
#include "s4.h"
#include "addons/CGoldPlusCompatibility.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "io/CFileEx.hpp"
#include "util/GameHeap.hpp"

using engine::guiengine::GuiDialogRecord;

namespace addons {

CGoldPlusCompatibility::GameData CGoldPlusCompatibility::s_gameData = CGoldPlusCompatibility::GameData::Unknown;

namespace {
/* the set: the dialog count at +4, one dword offset per dialog from +0x10 */
uint32_t DialogCount(const void *guiSet) { return static_cast<const uint32_t *>(guiSet)[1]; }

GuiDialogRecord *Dialog(void *guiSet, uint32_t index)
{
    const uint32_t offset = static_cast<const uint32_t *>(guiSet)[4 + index];
    return reinterpret_cast<GuiDialogRecord *>(static_cast<uint8_t *>(guiSet) + offset);
}
} /* namespace */

bool CGoldPlusCompatibility::IsOlderStartScreensGuiSet(void *guiSet)
{
    GuiDialogRecord *mainMenu = Dialog(guiSet, 0);
    for (int i = 0; i < mainMenu->controlCount; ++i)
        if (mainMenu->Controls()[i].id == kMissionCD3Button)
            return false;
    return true;
}

/* for a race's set that is loaded before the start screens (a map started without the menu) */
bool CGoldPlusCompatibility::HasOlderGameData()
{
    if (s_gameData == GameData::Unknown) {
        io::CFileEx file;
        FileEx_Construct(&file);
        S4R_CFileEx_OpenC(FileEx_Base(&file), "Menu\\GUISetStartscreens.dat", 6, 0, FILEEX_H, 0x5C);
        const uint32_t size = S4R_CFileEx_GetSize(&file);
        void *guiSet = game_new(size);
        S4R_CFileEx_Read(FileEx_Base(&file), guiSet, 1, size, FILEEX_H, 0x6E);
        S4R_CFileEx_Close(FileEx_Base(&file), FILEEX_H, 0x92);
        s_gameData = IsOlderStartScreensGuiSet(guiSet) ? GameData::GoldPlus : GameData::Current;
        game_delete(guiSet);
        FileEx_Destruct(&file);
    }
    return s_gameData == GameData::GoldPlus;
}

void CGoldPlusCompatibility::RenumberControls(void *guiSet, uint16_t firstId)
{
    for (uint32_t d = 0; d < DialogCount(guiSet); ++d) {
        GuiDialogRecord *dialog = Dialog(guiSet, d);
        for (int i = 0; i < dialog->controlCount; ++i)
            if (dialog->Controls()[i].id >= firstId)
                ++dialog->Controls()[i].id;
    }
}

void CGoldPlusCompatibility::AdaptStartScreensGuiSet(void *guiSet)
{
    s_gameData = IsOlderStartScreensGuiSet(guiSet) ? GameData::GoldPlus : GameData::Current;
    if (s_gameData == GameData::GoldPlus) {
        RenumberControls(guiSet, kFirstRenumberedStartScreensControl);
        S4R_Log("Gold+ compatibility: older game.lib, start screen control ids renumbered");
    }
}

void CGoldPlusCompatibility::AdaptRaceGuiSet(void *guiSet)
{
    if (HasOlderGameData()) {
        RenumberControls(guiSet, kFirstRenumberedRaceControl);
        S4R_Log("Gold+ compatibility: older game.lib, in-game control ids renumbered");
    }
}

} /* namespace addons */

/*
 * game/states/dialogproc/BuildTabMessageProc.cpp - the message procedure of the in-game dialog 3 (0x56DB80; cdecl: msg, wParam,
 * lParam; returns false without the event engine, true otherwise). MainMessageProc opens it with control 0x25E
 * (OpenDialogCase(3, ...)). Ported from the listing; the original's exception frame only restores fs:[0], and its events are
 * temporaries, so the port has no unwind guard.
 *   msg 0: SelectControl(3, 0x218, true) on the GUI engine.
 *   msg 1: the GUI sound 1 when bit 16 of wParam is set, else 0.
 *   msg 3: the low word of wParam is the control 0x218..0x21C (the tabs 0..4); any other control does nothing. A tab does
 *          nothing when the handler's panelDialog (+0x1C) is its own number (9..13). Otherwise the menu opening of
 *          game/states/dialogproc/DialogMenuRecord.hpp is sent with the tab's row keys: the logic 0x1CC, the plain 0x260, the sound 2, the
 *          record, the logic 0x192 and the logic 0x1AC (lParam = the record). The tab 0x21B also plays the sound 2 after the
 *          logic 0x1AC.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 *   every other message returns true.
 * The row keys of each tab; the tab byte; the panelDialog that stops the tab:
 *   0x218 tab 0, panelDialog 9:  3, 2, 4, 1, 0x28, 0x29, 0x2A, 0x0E, 0, 0
 *   0x219 tab 2, panelDialog 10: 0x0F, 0x14, 0x11, 0x10, 0x12, 0x13, 0x15, 0x16, (race 1: 0x19, else 0), 0
 *   0x21A tab 1, panelDialog 11: 0x0B, 0x0C, 9, 0x0A, 8, 6, 7, 5, (race 1: 0x26, race 2: 0x24, race 4: 0x52, else 0x23),
 *                                 (race 1: 0x27, race 2: 0x25, race 4: 0x51, else 0)
 *   0x21B tab 3, panelDialog 12: 0x22, 0x21, 0x0D, 0x20, 0x1F, 0x1E, 0x2B, 0x2C, 0, 0
 *   0x21C tab 4, panelDialog 13: 0x18, 0x2E, 0x2F, 0x2D, 0x30, 0x1B, 0x17, 0, 0, (race 1: 0, else 0x1C)
 * The race is the race of the local player (CPlayerInfo::race, the dword at 0x7D19B4 + 0x30 * local).
 */
#include "game/BuildMenuDialog.hpp"
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "CGuiEventHandler.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/states/dialogproc/DialogMenuRecord.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/states/dialogproc/InGameDialogProcs.hpp"
#include "game/RaceKind.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace BuildMenuDialog = game::BuildMenuDialog;

using namespace game::states::dialogproc;

namespace {

/* the dialog number of this procedure (the GUI engine's SelectControl) and the first control (tab 0) */
constexpr engine::GuiDialog DIALOG_NUMBER = engine::GuiDialog::Dialog03;
constexpr unsigned CONTROL_FIRST = ControlWord(GuiButton::BuildTabBasic);
constexpr unsigned CONTROL_LAST = ControlWord(GuiButton::BuildTabMilitary);

/* the race of the local player (the record's race dword: 1, 2, 3 and 4 are the races the tables use) */
int LocalRace()
{
    return game::CPlayerManager::Info(game::CPlayerManager::LocalPlayer()).race;
}

/* the tab 0x218: nothing while the panel dialog is 9 */
void OpenTab0()
{
    if (CGuiEventHandler::Current()->panelDialog == BuildMenuDialog::Basic)
        return;
    static const unsigned keys[MENU_ROW_COUNT] = {3, 2, 4, 1, 0x28, 0x29, 0x2A, 0x0E, 0, 0};
    SendMenuOpen(0, keys);
}

/* the tab 0x219: nothing while the panel dialog is 10 */
void OpenTab1()
{
    if (CGuiEventHandler::Current()->panelDialog == BuildMenuDialog::Metal)
        return;
    const int race = LocalRace();
    const unsigned keys[MENU_ROW_COUNT] = {
        0x0F, 0x14, 0x11, 0x10, 0x12, 0x13, 0x15, 0x16,
        game::IsRace(race, game::RaceKind::Vikings) ? 0x19u : 0u,
        0,
    };
    SendMenuOpen(2, keys);
}

/* the tab 0x21A: nothing while the panel dialog is 11 */
void OpenTab2()
{
    if (CGuiEventHandler::Current()->panelDialog == BuildMenuDialog::Food)
        return;
    const int race = LocalRace();
    unsigned row8 = 0x23;
    unsigned row9 = 0;
    if (game::IsRace(race, game::RaceKind::Vikings)) {
        row8 = 0x26;
        row9 = 0x27;
    } else if (game::IsRace(race, game::RaceKind::Mayans)) {
        row8 = 0x24;
        row9 = 0x25;
    } else if (game::IsRace(race, game::RaceKind::Trojans)) {
        row8 = 0x52;
        row9 = 0x51;
    }
    const unsigned keys[MENU_ROW_COUNT] = {0x0B, 0x0C, 9, 0x0A, 8, 6, 7, 5, row8, row9};
    SendMenuOpen(1, keys);
}

/* the tab 0x21B: nothing while the panel dialog is 12; the click sound is played once more after the logic event 0x1AC */
void OpenTab3()
{
    if (CGuiEventHandler::Current()->panelDialog == BuildMenuDialog::Transport)
        return;
    static const unsigned keys[MENU_ROW_COUNT] = {0x22, 0x21, 0x0D, 0x20, 0x1F, 0x1E, 0x2B, 0x2C, 0, 0};
    SendMenuOpen(3, keys);
    S4R_GuiSound(SOUND_CLICK);
}

/* the tab 0x21C: nothing while the panel dialog is 13 */
void OpenTab4()
{
    if (CGuiEventHandler::Current()->panelDialog == BuildMenuDialog::Military)
        return;
    const int race = LocalRace();
    const unsigned keys[MENU_ROW_COUNT] = {
        0x18, 0x2E, 0x2F, 0x2D, 0x30, 0x1B, 0x17, 0,
        0,
        game::IsRace(race, game::RaceKind::Vikings) ? 0u : 0x1Cu,
    };
    SendMenuOpen(4, keys);
}

} // namespace

/* 0x56DB80 (cdecl; the in-game dialog 3). See the file comment above. */
bool CC_CDECL S4R_BuildTab_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned control = (unsigned)wParam & WORD_MASK;
    switch (msg) {
    case MSG_TEXTS:                                 /* msg 0 */
        engine::IGuiEngine::Current()->SelectControl(DIALOG_NUMBER, CONTROL_FIRST, true);
        return true;
    case MSG_SOUND:                                 /* msg 1 */
        S4R_GuiSound(Bit16((unsigned)wParam));
        return true;
    case MSG_EVENT:                                 /* msg 3 */
        if (control < CONTROL_FIRST || control > CONTROL_LAST)
            return true;
        switch (control) {
        case ControlWord(GuiButton::BuildTabBasic): OpenTab0(); break;
        case ControlWord(GuiButton::BuildTabMetal): OpenTab1(); break;
        case ControlWord(GuiButton::BuildTabFood): OpenTab2(); break;
        case ControlWord(GuiButton::BuildTabTown): OpenTab3(); break;
        default: OpenTab4(); break;
        }
        return true;
    case MSG_TOOLTIP:                               /* msg 8 */
        SetTooltipOf(lParam, false);
        return true;
    case MSG_TOOLTIP_EXT:                           /* msg 9 */
        SetTooltipOf(lParam, true);
        return true;
    default:
        return true;
    }
}

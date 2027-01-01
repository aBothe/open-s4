/*
 * game/states/dialogproc/SettlersTabMessageProc.cpp - the message procedure of the in-game dialog 4 (0x56E9E0; cdecl: msg, wParam,
 * lParam; returns false without the event engine, true otherwise). MainMessageProc opens it with control 0x25F
 * (OpenDialogCase(4, ...)). Ported from the listing; the original's exception frame only restores fs:[0], and its events are
 * temporaries, so the port has no unwind guard.
 *   msg 0: SelectControl(4, 0x2EB, true) on the GUI engine.
 *   msg 1: the GUI sound 1 when bit 16 of wParam is set, else 0.
 *   msg 3: the low word of wParam is the control 0x2E9..0x2EC; any other control does nothing:
 *          0x2E9: the click sound 2, the logic events 0x192 and 0x1AF (lParam 0).
 *          0x2EA: the click sound 2, the logic events 0x192 and 0x1AE (lParam 0).
 *          0x2EB: the statistic table (below), the click sound 2, the logic events 0x192 and 0x1AD (lParam 0).
 *          0x2EC: the click sound 2 and the logic event 0x192; then the handler's panel dialog (+0x1C) is closed when it is not
 *                 -1 (and set to -1), and dialog 0x1D is opened with the procedure 0x5674E0 (S4R_FindSettler_MessageProc)
 *                 and set as the panel dialog. Nothing happens without the handler (CGuiEventHandler::Current()).
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 *   every other message returns true.
 * The statistic table of 0x2EB: the header dword at 0x79486C is 0x1D; the 8-byte entries at 0x794890 + 8 * i (i = 0..35) get
 * their key dword (the second dword of each entry is not written here). Entries 22, 23, 24 and 33 depend on the race of the
 * local player (CPlayerInfo::race): race 1 gives 0x19, 0x1A, 0x15, 0x26; race 2 gives 0x1B, 0x1C, 0x16, 0x29; race 4 gives 0x40,
 * 0x41, 0x16, 0x3D; any other race gives 0x18, 0x16, 0 and 0x23.
 */
#include "game/info/CSettlerStatisticInfo.hpp"
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "CGuiEventHandler.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/states/dialogproc/DialogPanelSwap.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/states/dialogproc/InGameDialogProcs.hpp"
#include "game/RaceKind.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the dialog number of this procedure and the controls 0x2E9..0x2EC (the statistic table is written by 0x2EB) */
constexpr engine::GuiDialog DIALOG_NUMBER = engine::GuiDialog::Dialog04;
constexpr unsigned CONTROL_FIRST = ControlWord(GuiButton::SettlersTabSpecialists);
constexpr unsigned CONTROL_LAST = ControlWord(GuiButton::SettlersTabFindSettler);
constexpr unsigned CONTROL_TABLE = ControlWord(GuiButton::SettlersTabJobOverview);
constexpr unsigned CONTROL_CLOSE_AND_OPEN = ControlWord(GuiButton::SettlersTabFindSettler);

/* the dialog 0x1D that control 0x2EC opens (its procedure is 0x5674E0) */
constexpr engine::GuiDialog DIALOG_1D = engine::GuiDialog::Dialog1D;

/* the statistic table: the header dword and the 8-byte entries (the key dword of entry i at 0x794890 + 8 * i) */
/* the header dword of the table, and entry 31 (0x794988), both 0x1D (the dialog number, the value the original keeps in esi) */
constexpr uint32_t STAT_HEADER = 0x1D;
constexpr uint32_t STAT_ENTRY_31 = 0x1D;
uint32_t &StatHeader() { return ::game::info::CSettlerStatisticInfo::Instance().firstDword; }
/* the key dword of statistic entry index (the entries are 8 bytes from 0x794890) */
uint32_t &StatKey(unsigned index) { return reinterpret_cast<uint32_t &>(::game::info::CSettlerStatisticInfo::Instance().slots[index].flag); }
void SetStatKey(unsigned index, uint32_t key)
{
    StatKey(index) = key;
}

/* the race of the local player (the dword of the player record at 0x7D19B4 + 0x30 * local) */
int LocalRace()
{
    return game::CPlayerManager::Info(game::CPlayerManager::LocalPlayer()).race;
}

/* control 0x2EB: the statistic table, then the rows that depend on the race */
void WriteStatisticTable()
{
    StatHeader() = STAT_HEADER;
    SetStatKey(0, 1);
    SetStatKey(1, 2);
    SetStatKey(2, 3);
    SetStatKey(3, 4);
    SetStatKey(4, 6);
    SetStatKey(5, 0x0C);
    SetStatKey(6, 0x0E);
    SetStatKey(7, 5);
    SetStatKey(8, 0x0D);
    SetStatKey(9, 0x0F);
    SetStatKey(10, 8);
    SetStatKey(11, 7);
    SetStatKey(12, 0x0B);
    SetStatKey(13, 0x12);
    SetStatKey(14, 9);
    SetStatKey(15, 0x10);
    SetStatKey(16, 0x11);
    SetStatKey(17, 0x0A);
    SetStatKey(18, 0x13);
    SetStatKey(19, 0x17);
    SetStatKey(20, 0x38);
    SetStatKey(21, 0x14);
    SetStatKey(25, 0);
    SetStatKey(26, 0x32);
    SetStatKey(27, 0x31);
    SetStatKey(28, 0x30);
    SetStatKey(29, 0x2F);
    SetStatKey(30, 0x2E);
    SetStatKey(31, STAT_ENTRY_31);
    SetStatKey(32, 0x20);
    SetStatKey(34, 0x2C);
    SetStatKey(35, 0x2D);

    const int race = LocalRace();
    uint32_t key22 = 0x18;
    uint32_t key23 = 0x16;
    uint32_t key24 = 0;
    uint32_t key33 = 0x23;
    if (game::IsRace(race, game::RaceKind::Vikings)) {
        key22 = 0x19; key23 = 0x1A; key24 = 0x15; key33 = 0x26;
    } else if (game::IsRace(race, game::RaceKind::Mayans)) {
        key22 = 0x1B; key23 = 0x1C; key24 = 0x16; key33 = 0x29;
    } else if (game::IsRace(race, game::RaceKind::Trojans)) {
        key22 = 0x40; key23 = 0x41; key24 = 0x16; key33 = 0x3D;
    }
    SetStatKey(22, key22);
    SetStatKey(23, key23);
    SetStatKey(24, key24);
    SetStatKey(33, key33);
}

/* control 0x2EC: the panel dialog is closed when it is set (not -1), then dialog 0x1D is opened and becomes the panel dialog;
 * nothing happens without the handler */
void SwapToDialog1D()
{
    SwapPanelDialog(DIALOG_1D, &S4R_FindSettler_MessageProc);
}

/* a click on a control: the sound 2 and the events of the control */
void OnClick(unsigned control)
{
    switch (control) {
    case ControlWord(GuiButton::SettlersTabSpecialists):
        S4R_GuiSound(SOUND_CLICK);
        SendLogic(0x192, 0, 0);
        SendLogic(0x1AF, 0, 0);
        break;
    case ControlWord(GuiButton::SettlersTabBasicOccupations):
        S4R_GuiSound(SOUND_CLICK);
        SendLogic(0x192, 0, 0);
        SendLogic(0x1AE, 0, 0);
        break;
    case CONTROL_TABLE:
        WriteStatisticTable();
        S4R_GuiSound(SOUND_CLICK);
        SendLogic(0x192, 0, 0);
        SendLogic(0x1AD, 0, 0);
        break;
    case CONTROL_CLOSE_AND_OPEN:
        S4R_GuiSound(SOUND_CLICK);
        SendLogic(0x192, 0, 0);
        SwapToDialog1D();
        break;
    default:
        break;
    }
}

} // namespace

/* 0x56E9E0 (cdecl; the in-game dialog 4). See the file comment above. */
bool CC_CDECL S4R_SettlersTab_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    const unsigned control = (unsigned)wParam & WORD_MASK;
    switch (msg) {
    case MSG_TEXTS:                                 /* msg 0 */
        engine::IGuiEngine::Current()->SelectControl(DIALOG_NUMBER, CONTROL_TABLE, true);
        return true;
    case MSG_SOUND:                                 /* msg 1 */
        S4R_GuiSound(Bit16((unsigned)wParam));
        return true;
    case MSG_EVENT:                                 /* msg 3 */
        if (control >= CONTROL_FIRST && control <= CONTROL_LAST)
            OnClick(control);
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

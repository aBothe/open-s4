/*
 * game/states/dialogproc/StorageMessageProc.cpp - the message procedure of dialog 0x10 (0x529560; cdecl: msg, wParam, lParam; returns
 * false without the event engine, true otherwise). The dialog is the race panel of object type 4 (the race rows). Ported from
 * the listing. The original's exception frame only restores fs:[0] on the way out. The CEvn_Logic records are plain stack
 * objects without destructor work, so the port has no unwind guard.
 *   msg 0: the busy flag 0xA094DC is cleared, the race index 0xA094E0 becomes the first dword of the local player's record
 *          (0x7D19B4 + 48 * LocalPlayer()), then the refresh S4R_RefreshRaceRows (0x528AC0) runs.
 *   msg 1: the GUI sound of bit 16 of lParam (0 or 1).
 *   msg 3: the low word of wParam (0x3CA to 0x3FC) picks the event; each sends a logic event with sender 0, then the GUI sound 2:
 *          0x3CA logic 0x198 (wParam 0, lParam 0); 0x3CB logic 0x194 (0, 0);
 *          0x3CC logic 0x196 with lParam 0 when bit 16 of wParam is set, else lParam 1 (wParam 0);
 *          0x3E7 logic 0x1BB (0, -1); 0x3E8 logic 0x1BC (0, -1);
 *          0x3E9 to 0x3F2 logic 0x1BC with wParam 1 and lParam 0 to 9; 0x3F3 to 0x3FC logic 0x1BC with wParam 0 and lParam 0 to 9.
 *          The words 0x3CD to 0x3E6 and the others do nothing.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/CPlayerManager.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/GuiRefreshRaceRows.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;
using game::racerows::RaceIndex;
using game::racerows::RowsBusyFlag;

namespace {

/* the words of the events (the low word of wParam) and the logic events they send */
constexpr unsigned WORD_FIRST = ControlWord(GuiButton::StorageNextBuilding);
constexpr unsigned WORD_LAST = ControlWord(GuiButton::StorageGoods20);
constexpr unsigned WORD_EVENT_0 = ControlWord(GuiButton::StorageNextBuilding);          /* logic 0x198 */
constexpr unsigned WORD_EVENT_1 = ControlWord(GuiButton::StorageCrushBuilding);          /* logic 0x194 */
constexpr unsigned WORD_EVENT_BIT16 = ControlWord(GuiButton::StorageStopProduction);      /* logic 0x196, lParam from bit 16 */
constexpr unsigned WORD_EVENT_1BB = ControlWord(GuiButton::StorageFull);        /* logic 0x1BB with lParam -1 */
constexpr unsigned WORD_EVENT_1BC_MINUS1 = ControlWord(GuiButton::StorageEmpty); /* logic 0x1BC with lParam -1 */
constexpr unsigned WORD_EVENT_WPARAM1 = ControlWord(GuiButton::StorageGoods1);    /* the first of the logics 0x1BC with wParam 1, lParam 0 to 9 */
constexpr unsigned WORD_EVENT_WPARAM0 = ControlWord(GuiButton::StorageGoods11);    /* the first of the logics 0x1BC with wParam 0, lParam 0 to 9 */

/* 0xA094E0: the race index, set to the local player's race (CPlayerInfo::race); 0xA094DC: the rows-busy byte */


/* the event of a word of the range 0x3E9 to 0x3FC: the logic 0x1BC with wParam 1 (words 0x3E9 to 0x3F2) or 0 (words 0x3F3 to
   0x3FC) and lParam from the word's position (0 to 9); the words 0x3E9 and 0x3F3 start the two runs */
void SendRaceRowEvent(unsigned word)
{
    const bool wParamOne = word < WORD_EVENT_WPARAM0;
    const unsigned first = wParamOne ? WORD_EVENT_WPARAM1 : WORD_EVENT_WPARAM0;
    SendLogicThenSound(0x1BC, wParamOne ? 1u : 0u, word - first);
}

} // namespace

/* 0x529560 (cdecl; dialog 0x10, the race panel). See the header comment above for the messages. */
bool CC_CDECL S4R_Storage_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS: {
        RowsBusyFlag() = 0;
        const uint32_t player = static_cast<uint32_t>(game::CPlayerManager::LocalPlayer());
        RaceIndex() = game::CPlayerManager::Info(static_cast<int>(player)).race;
        S4R_RefreshRaceRows();
        return true;
    }
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        if (word < WORD_FIRST || word > WORD_LAST)
            return true;
        switch (word) {
        case WORD_EVENT_0: SendLogicThenSound(0x198, 0, 0); break;
        case WORD_EVENT_1: SendLogicThenSound(0x194, 0, 0); break;
        case WORD_EVENT_BIT16:
            SendLogicThenSound(0x196, 0, Bit16((unsigned)wParam) ? 0u : 1u);
            break;
        case WORD_EVENT_1BB: SendLogicThenSound(0x1BB, 0, static_cast<unsigned>(-1)); break;
        case WORD_EVENT_1BC_MINUS1: SendLogicThenSound(0x1BC, 0, static_cast<unsigned>(-1)); break;
        default:
            /* 0x3E9 to 0x3FC (wParam 1, then 0); the words 0x3CD to 0x3E6 do nothing */
            if (word >= WORD_EVENT_WPARAM1)
                SendRaceRowEvent(word);
            break;
        }
        return true;
    }
    case MSG_TOOLTIP:
        SetTooltipOf(lParam, false);
        return true;
    case MSG_TOOLTIP_EXT:
        SetTooltipOf(lParam, true);
        return true;
    default:
        return true;
    }
}

/*
 * game/states/dialogproc/InGameMessageDialogsStorageWorkshop.cpp - the message procedures of three GUI dialogs, ported from the original's
 * dialog procedures (all cdecl: msg, wParam, lParam; each returns false without the event engine and true otherwise):
 *   0x52E300  dialog 0x17 (the storage statistic): case 0 clears the busy byte 0xA09508, sets the pending byte 0xA0950B and runs
 *             0x52E060 (S4R_RefreshStorageStats). Case 3: word 0x645 sends a CEvn_Logic 0x198 (imported constructor), 0x646 one 0x194,
 *             0x647 one 0x196 (lParam 0 when wParam bit 16 is set, else 1; nothing while 0xA09508 is set), 0x657 a CEvn_Logic 0x1C9
 *             when bit 16 is set, else a CEvn_Logic 0x1CC and a plain CEvn_Event 0x260. The words 0x645 to 0x647 and 0x657 play the
 *             GUI sound 2 after their events.
 *   0x52C460  dialog 0x18 (the workshop): case 0 clears 0xA094F4 and runs 0x52C0B0 (S4R_RefreshWorkshopPanel). Case 3: words 0x553
 *             (0x198), 0x554 (0x194) and 0x555 (0x196; nothing while 0xA094F4 is set) as above; 0x565 a CEvn_Logic 0x1CB when bit 16 is
 *             set, else 0x1CC and the plain 0x260; 0x567 a CEvn_Logic 0x1BF.
 *   0x52BAA0  dialog 0x13 (the vehicle panel): case 0 clears 0xA094F0 and runs 0x52B670 (S4R_RefreshDialog13Panel). Case 3: words
 *             0x449 (0x198), 0x44A (0x194) and 0x44B (0x196; nothing while 0xA094F0 is set); word 0x472 does nothing while 0xA094F0 is
 *             set, else with bit 16 set it sends a CEvn_Logic 0x1C4 when the byte 0x794AC0 is 0x15, 0x1C5 when it is 0x16 (no event
 *             otherwise), and with bit 16 clear a CEvn_Logic 0x1CC and the plain 0x260.
 * Every sending case plays the GUI sound 2 after its events. The messages of each procedure: 0 the texts, 1 the GUI sound (bit 16
 * of lParam), 3 the events, 8 the tooltip (the text of lParam, the empty text for -1), 9 the extended tooltip. All others return true.
 * The original's exception frame only restores fs:[0] on the way out. The events are plain stack records with trivial destructors,
 * so the port has no unwind guard.
 */
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/GuiRefreshStatPanels.hpp"
#include "game/GuiRefreshWorkshop.hpp"
#include "game/GuiRefreshDialog13.hpp"
#include "game/states/dialogproc/InGameMessageDialogsStorageWorkshop.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/roles/buildings/CMineRole.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the busy, pending and state bytes of the three dialogs (the refresh functions named in the headers keep them) */

/* the same event as SendLogic(type, 0, 0), for which the original calls the constructor of CEvn_Event */
void SendImportedLogic(unsigned type)
{
    engine::CEvn_Logic ev(type);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

} // namespace

/* 0x52E300 (cdecl; dialog 0x17). The events of case 3 are listed in the header comment above. */
bool CC_CDECL S4R_StorageStatistic_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        ::GuiRefreshStatPanels::StorageBusyFlag() = 0;
        ::GuiRefreshStatPanels::StoragePendingFlag() = 1;
        S4R_RefreshStorageStats();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        if (word == ControlWord(GuiButton::StorageStatisticNextBuilding))
            SendImportedLogic(0x198);
        else if (word == ControlWord(GuiButton::StorageStatisticCrushBuilding))
            SendImportedLogic(0x194);
        else if (word == ControlWord(GuiButton::StorageStatisticStopProduction)) {
            if (::GuiRefreshStatPanels::StorageBusyFlag() != 0)
                return true;
            SendLogic(0x196, 0, Bit16((unsigned)wParam) != 0 ? 0 : 1);
        } else if (word == ControlWord(GuiButton::StorageStatisticSidebarMenu)) {
            if (Bit16((unsigned)wParam) != 0) {
                SendLogic(0x1C9, 0, 0);
            } else {
                SendLogic(0x1CC, 0, 0);
                SendPlainEvent(EVENT_PLAIN_AFTER_1CC);
            }
        } else
            return true;
        S4R_GuiSound(SOUND_CLICK);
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

/* 0x52C460 (cdecl; dialog 0x18). The events of case 3 are listed in the header comment above. */
bool CC_CDECL S4R_Workshop_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        ::GuiRefreshWorkshop::RefreshBusyFlag() = 0;
        S4R_RefreshWorkshopPanel();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        if (word == ControlWord(GuiButton::WorkshopNextBuilding))
            SendImportedLogic(0x198);
        else if (word == ControlWord(GuiButton::WorkshopCrushBuilding))
            SendImportedLogic(0x194);
        else if (word == ControlWord(GuiButton::WorkshopStopProduction)) {
            if (::GuiRefreshWorkshop::RefreshBusyFlag() != 0)
                return true;
            SendLogic(0x196, 0, Bit16((unsigned)wParam) != 0 ? 0 : 1);
        } else if (word == ControlWord(GuiButton::WorkshopSidebarMenu)) {
            if (Bit16((unsigned)wParam) != 0) {
                SendImportedLogic(0x1CB);
            } else {
                SendLogic(0x1CC, 0, 0);
                SendPlainEvent(EVENT_PLAIN_AFTER_1CC);
            }
        } else if (word == ControlWord(GuiButton::WorkshopCrushVehicle))
            SendLogic(0x1BF, 0, 0);
        else
            return true;
        S4R_GuiSound(SOUND_CLICK);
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

/* 0x52BAA0 (cdecl; dialog 0x13). The events of case 3 are listed in the header comment above. */
bool CC_CDECL S4R_WorkUpBuilding_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        ::GuiRefreshDialog13::Dialog13BusyFlag() = 0;
        S4R_RefreshDialog13Panel();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        if (word == ControlWord(GuiButton::WorkUpBuildingNextBuilding))
            SendImportedLogic(0x198);
        else if (word == ControlWord(GuiButton::WorkUpBuildingCrushBuilding))
            SendImportedLogic(0x194);
        else if (word == ControlWord(GuiButton::WorkUpBuildingStopProduction)) {
            if (::GuiRefreshDialog13::Dialog13BusyFlag() != 0)
                return true;
            SendLogic(0x196, 0, Bit16((unsigned)wParam) != 0 ? 0 : 1);
        } else if (word == ControlWord(GuiButton::WorkUpBuildingSidebarMenu)) {
            if (::GuiRefreshDialog13::Dialog13BusyFlag() != 0)
                return true;
            if (Bit16((unsigned)wParam) != 0) {
                if (::game::roles::buildings::CMineRole::StatTypeLow() == 0x15)
                    SendLogic(0x1C4, 0, 0);
                else if (::game::roles::buildings::CMineRole::StatTypeLow() == 0x16)
                    SendLogic(0x1C5, 0, 0);
                /* other state types: no event, the sound still plays (the original's jump to the sound) */
            } else {
                SendLogic(0x1CC, 0, 0);
                SendPlainEvent(EVENT_PLAIN_AFTER_1CC);
            }
        } else
            return true;
        S4R_GuiSound(SOUND_CLICK);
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

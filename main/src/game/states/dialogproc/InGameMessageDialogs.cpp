/*
 * game/states/dialogproc/InGameMessageDialogs.cpp - the message procedures of five GUI dialogs, ported from the original's
 * dialog procedures (all cdecl: msg, wParam, lParam; each returns false without the event engine and true otherwise):
 *   0x528320  dialog 0x0F (the type panel of type 0): control 0x1D9 visibility, the routine 0x5281C0, the events 0x194 and 0x198
 *   0x52F840  dialog 0x2B (the type panel of type 10): the routine 0x52F7C0, the event 0x195 (wParam 1 or 0)
 *   0x5541F0  dialog 0x1B: the flag 0xA18154, the routines 0x554030 and 0x553FA0, the event 0x1B8 for control 0x143
 *   0x568400  dialog 0x1F: the flag 0xA30CBC, the routine 0x568260, the event 0x1B8 for control 0x546
 *   0x55E150  the bar dialog (0x3B): the sound, the events 0x269 and 0x1773 for the word 0x37B, the tooltips
 *   0x528760  dialog 0x2A (the in-game labels): the routine 0x528650, the events 0x1AB, 0x1A1, 0x1A6 (wParam 0x2CA, 0x2DA, 0x2E6)
 *   0x52B210  dialog 0x12 (the resource collector): the busy byte 0xA094EC, the routine 0x52AF70, the events 0x198, 0x193,
 *             0x194 (wParam 0x43B to 0x43D), 0x196 for 0x43E (lParam 0 when wParam bit 16 is set, else 1)
 *   0x52CCC0  dialog 0x14 (the selection info): the busy byte 0xA094F8, the routine 0x52CA20, the events 0x198, 0x194,
 *             0x196 (wParam 0x56B to 0x56D; 0x56D as 0x43E)
 * The original's exception frame only restores fs:[0] on the way out. Nothing in these bodies owns an object that needs
 * unwinding (the events are plain stack records), so the port has no unwind guard.
 * The messages of each procedure: 0 the texts or the flag reset, 1 the GUI sound (bit 16 of the word), 3 the events,
 * 8 the tooltip (the text of lParam, the empty text for -1), 9 the extended tooltip. All other messages return true.
 */
#include "msvc6.h"
#include "game/states/dialogproc/MessageProcs.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/GuiRefreshBuildings.hpp"
#include "game/GuiRefresh.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "game/GuiRefreshUnits.hpp"
#include "game/GuiRefreshResourceCollector.hpp"
#include "game/GuiRefreshSelectionInfo.hpp"
#include "game/states/dialogproc/DialogProcHelpers.hpp"
#include "game/roles/buildings/CEyeCatcherRole.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

using namespace game::states::dialogproc;

namespace {

/* the same event as SendLogicThenSound(type, 0, 0), for which the original calls the constructor of CEvn_Event (the original's
   calls at 0x52B345, 0x52B3AB and 0x52CF72 go through it; the inline constructor fills the same fields) */
void SendImportedLogicThenSound(unsigned type)
{
    engine::CEvn_Logic ev(type);
    engine::IEventEngine::Current()->SendAMessage(ev);
    S4R_GuiSound(SOUND_CLICK);
}

} // namespace

/* 0x528320 (cdecl; dialog 0x0F). Case 0: the control 0x1D9 is shown for the modes 0x28, 0x29 and 0x2A of the byte
   0x794650, then the routine 0x5281C0 runs. Case 3: the word 0x1D1 sends a CEvn_Logic 0x198, the word 0x1D2 a 0x194. */
bool CC_CDECL S4R_Building_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    constexpr engine::GuiDialog DIALOG = engine::GuiDialog::Dialog0F;
    constexpr int CONTROL = 0x1D9;
    switch (msg) {
    case MSG_TEXTS: {
        uint8_t mode = ::game::roles::buildings::CEyeCatcherRole::StatTypeLow();
        bool visible = (mode == 0x28 || mode == 0x29 || mode == 0x2A);
        engine::IGuiEngine::Current()->SetControlVisibility(DIALOG, CONTROL, visible);
        S4R_RefreshEyeCatcherStats();
        return true;
    }
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        unsigned word = (unsigned)wParam & WORD_MASK;
        if (word == ControlWord(GuiButton::BuildingNextBuilding))
            SendLogicThenSound(0x198, 0, 0);
        else if (word == ControlWord(GuiButton::BuildingCrushBuilding))
            SendLogicThenSound(0x194, 0, 0);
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

/* 0x52F840 (cdecl; dialog 0x2B). Case 0: the routine 0x52F7C0. Case 3: the word 0x707 sends a CEvn_Logic 0x195 with
   wParam 1, the word 0x708 one with wParam 0. */
bool CC_CDECL S4R_CrushConfirm_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        S4R_RefreshExchangeTexts();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        unsigned word = (unsigned)wParam & WORD_MASK;
        if (word == ControlWord(GuiButton::CrushConfirmYes))
            SendLogicThenSound(0x195, 1, 0);
        else if (word == ControlWord(GuiButton::CrushConfirmNo))
            SendLogicThenSound(0x195, 0, 0);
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

/* 0x5541F0 (cdecl; dialog 0x1B). The byte 0xA18154 is the dialog's busy flag: case 0 clears it and runs 0x554030 and
   0x553FA0. While it is set, the sound and the event are skipped. The sound (case 1) and the event (case 3) read lParam,
   not wParam: case 3 sends a CEvn_Logic 0x1B8 (wParam 0) for the control 0x143 in the low word of lParam, with lParam 1
   when bit 16 of lParam is set, else 0. */
bool CC_CDECL S4R_GoodsMenu_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        ::GuiRefreshDialogs::GoodsBusyFlag() = 0;
        S4R_InitGoodsControlTable();
        S4R_RefreshGoodsSelection();
        return true;
    case MSG_SOUND:
        if (::GuiRefreshDialogs::GoodsBusyFlag() != 0)
            return true;
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT:
        if (::GuiRefreshDialogs::GoodsBusyFlag() != 0)
            return true;
        if (((unsigned)lParam & WORD_MASK) != ControlWord(GuiButton::GoodsMenuEcoSector))
            return true;
        SendLogicThenSound(0x1B8, 0, Bit16((unsigned)lParam));
        return true;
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

/* 0x568400 (cdecl; dialog 0x1F). The byte 0xA30CBC is the dialog's busy flag: case 0 clears it and runs 0x568260. While
   it is set, the sound and the event are skipped. The sound (case 1) and the event (case 3) read lParam, not wParam:
   case 3 sends a CEvn_Logic 0x1B8 (wParam 0, lParam = bit 16 of lParam) for the control 0x546 in the low word of lParam. */
bool CC_CDECL S4R_JobOverview_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        ::GuiRefresh::Dialog1FBusyFlag() = 0;
        S4R_RefreshDialog1FValues();
        return true;
    case MSG_SOUND:
        if (::GuiRefresh::Dialog1FBusyFlag() != 0)
            return true;
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT:
        if (::GuiRefresh::Dialog1FBusyFlag() != 0)
            return true;
        if (((unsigned)lParam & WORD_MASK) != ControlWord(GuiButton::JobOverviewEcoSector))
            return true;
        SendLogicThenSound(0x1B8, 0, Bit16((unsigned)lParam));
        return true;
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

/* 0x55E150 (cdecl; the bar dialog). The original's switch is a table over msg - 1 for msg 1 to 9: msg 1 the sound of
   wParam, msg 3 for the word 0x37B the plain events 0x269 and 0x1773 and the sound 2, msg 8 and 9 the tooltips.
   Messages 2, 4 to 7 and all others return true. */
bool CC_CDECL S4R_BarDialog_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case 1:
        S4R_GuiSound(Bit16((unsigned)wParam));
        return true;
    case 3:
        if (((unsigned)wParam & WORD_MASK) == ControlWord(GuiButton::MessagesToggle)) {
            SendPlainEvent(0x269);
            SendPlainEvent(0x1773);
            S4R_GuiSound(SOUND_CLICK);
        }
        return true;
    case 8:
        SetTooltipOf(lParam, false);
        return true;
    case 9:
        SetTooltipOf(lParam, true);
        return true;
    default:
        return true;
    }
}

/* 0x528760 (cdecl; dialog 0x2A). Case 0: the routine 0x528650. Case 1: the sound of lParam bit 16. Case 3 reads wParam: the
   word 0x2CA sends a CEvn_Logic 0x1AB, 0x2DA one 0x1A1 and 0x2E6 one 0x1A6 (all wParam 0, lParam 0, then the sound 2). */
bool CC_CDECL S4R_VehicleCargo_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        S4R_RefreshDialog2ALabels();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        unsigned word = (unsigned)wParam & WORD_MASK;
        if (word == ControlWord(GuiButton::VehicleCargoNext))
            SendLogicThenSound(engine::EvnEventType::kPanelNextVehicle, 0, 0);
        else if (word == ControlWord(GuiButton::VehicleCargoUnload))
            SendLogicThenSound(engine::EvnEventType::kPanelUnload, 0, 0);
        else if (word == ControlWord(GuiButton::VehicleCargoContextMenu))
            SendLogicThenSound(engine::EvnEventType::kPanelVehicleOverview, 0, 0);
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

/* 0x52B210 (cdecl; dialog 0x12). Case 0: the busy byte 0xA094EC is cleared, then the routine 0x52AF70 runs. Case 1: the sound
   of lParam bit 16 (no busy check). Case 3 reads wParam: 0x43B sends 0x198, 0x43C sends 0x193 and 0x43D sends 0x194 (wParam 0,
   lParam 0). 0x43E does nothing while the busy byte is set; else it sends 0x196 with lParam 0 when wParam bit 16 is set, else 1. */
bool CC_CDECL S4R_WorkingArea_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        ::GuiRefreshResourceCollector::RefreshBusyFlag() = 0;
        S4R_RefreshResourceCollectorPanel();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        unsigned word = (unsigned)wParam & WORD_MASK;
        if (word == ControlWord(GuiButton::WorkingAreaNextBuilding))
            SendImportedLogicThenSound(0x198);
        else if (word == ControlWord(GuiButton::WorkingAreaSetWorkingArea))
            SendImportedLogicThenSound(0x193);
        else if (word == ControlWord(GuiButton::WorkingAreaCrushBuilding))
            SendLogicThenSound(0x194, 0, 0);
        else if (word == ControlWord(GuiButton::WorkingAreaStopProduction)) {
            if (::GuiRefreshResourceCollector::RefreshBusyFlag() != 0)
                return true;
            SendLogicThenSound(0x196, 0, Bit16((unsigned)wParam) != 0 ? 0 : 1);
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

/* 0x52CCC0 (cdecl; dialog 0x14). Case 0: the busy byte 0xA094F8 is cleared, then the routine 0x52CA20 runs. Case 1: the sound
   of lParam bit 16 (no busy check). Case 3 reads wParam: 0x56B sends 0x198 (imported constructor), 0x56C sends 0x194 (wParam 0,
   lParam 0). 0x56D does nothing while the busy byte is set; else it sends 0x196 as 0x43E above. */
bool CC_CDECL S4R_Temple_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        ::GuiRefreshSelectionInfo::RefreshBusyFlag() = 0;
        S4R_RefreshSelectionInfo();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(Bit16((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        unsigned word = (unsigned)wParam & WORD_MASK;
        if (word == ControlWord(GuiButton::TempleNextBuilding))
            SendImportedLogicThenSound(0x198);
        else if (word == ControlWord(GuiButton::TempleCrushBuilding))
            SendLogicThenSound(0x194, 0, 0);
        else if (word == ControlWord(GuiButton::TempleStopProduction)) {
            if (::GuiRefreshSelectionInfo::RefreshBusyFlag() != 0)
                return true;
            SendLogicThenSound(0x196, 0, Bit16((unsigned)wParam) != 0 ? 0 : 1);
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

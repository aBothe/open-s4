/*
 * game/states/InGameMessageDialogsStorageWorkshop.cpp - the message procedures of three GUI dialogs, ported from the original's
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
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/GuiRefreshStatPanels.hpp"
#include "game/GuiRefreshWorkshop.hpp"
#include "game/GuiRefreshDialog13.hpp"
#include "game/states/InGameMessageDialogsStorageWorkshop.hpp"

namespace {

/* the message numbers shared by the dialogs */
constexpr int MSG_TEXTS = 0;
constexpr int MSG_SOUND = 1;
constexpr int MSG_EVENT = 3;
constexpr int MSG_TOOLTIP = 8;
constexpr int MSG_TOOLTIP_EXT = 9;

constexpr unsigned WORD_MASK = 0xFFFF;             /* the control id (low word of wParam) */
constexpr unsigned SOUND_FLAG = 0x10000;           /* bit 16 of a word: the sound 1 (not 0) */
constexpr int SOUND_AFTER_EVENT = 2;               /* the sound the events of the dialogs play */
constexpr int CONTROL_NONE = -1;                   /* lParam -1: the empty tooltip */

/* the busy, pending and state bytes of the three dialogs (the refresh functions named in the headers keep them) */
uint8_t &StorageBusyFlag() { return GAME_VAR(uint8_t, 0x00A09508); }
uint8_t &StoragePendingFlag() { return GAME_VAR(uint8_t, 0x00A0950B); }
uint8_t &WorkshopBusyFlag() { return GAME_VAR(uint8_t, 0x00A094F4); }
uint8_t &VehicleBusyFlag() { return GAME_VAR(uint8_t, 0x00A094F0); }
uint8_t &VehicleStateType() { return GAME_VAR(uint8_t, 0x00794AC0); } /* the low byte of the type word (see CMineRole) */

/* the GUI sound of a word: 1 when bit 16 is set, else 0 (the original's shr 0x10 and test cl,1) */
int SoundOfWord(unsigned word)
{
    return (word & SOUND_FLAG) ? 1 : 0;
}

/* a CEvn_Logic of the type with the words, sent to the event engine (sender from the engine's current handle) */
void SendLogic(unsigned type, unsigned wParam, unsigned lParam)
{
    engine::CEvn_Logic ev(type, wParam, 0);
    ev.lParam = lParam;
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the same event as SendLogic(type, 0, 0), built by the imported constructor of EventEngine.dll (the original calls it) */
void SendImportedLogic(unsigned type)
{
    engine::CEvn_Logic ev(0);
    engine::CEvn_Logic::FromImport(&ev, type, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* a plain CEvn_Event of the type (wParam 0, lParam 0) sent to the event engine */
void SendPlainEvent(unsigned type)
{
    engine::CEvn_Event ev(type, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the tooltip of the dialog's bottom control: the text of lParam, the empty text for -1 */
void SetTooltipOf(int lParam, bool extended)
{
    const char *text = (lParam == CONTROL_NONE)
        ? engine::IGuiEngine::EmptyText()
        : resources::CTextManager::Current()->GetText(lParam);
    if (extended)
        engine::IGuiEngine::Current()->SetTooltipExt(text);
    else
        engine::IGuiEngine::Current()->SetTooltip(text);
}

} // namespace

/* 0x52E300 (cdecl; dialog 0x17). The events of case 3 are listed in the header comment above. */
bool CC_CDECL S4R_Dialog17_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        StorageBusyFlag() = 0;
        StoragePendingFlag() = 1;
        S4R_RefreshStorageStats();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(SoundOfWord((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        if (word == 0x645)
            SendImportedLogic(0x198);
        else if (word == 0x646)
            SendImportedLogic(0x194);
        else if (word == 0x647) {
            if (StorageBusyFlag() != 0)
                return true;
            SendLogic(0x196, 0, SoundOfWord((unsigned)wParam) != 0 ? 0 : 1);
        } else if (word == 0x657) {
            if (SoundOfWord((unsigned)wParam) != 0) {
                SendLogic(0x1C9, 0, 0);
            } else {
                SendLogic(0x1CC, 0, 0);
                SendPlainEvent(0x260);
            }
        } else
            return true;
        S4R_GuiSound(SOUND_AFTER_EVENT);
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
bool CC_CDECL S4R_Dialog18_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        WorkshopBusyFlag() = 0;
        S4R_RefreshWorkshopPanel();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(SoundOfWord((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        if (word == 0x553)
            SendImportedLogic(0x198);
        else if (word == 0x554)
            SendImportedLogic(0x194);
        else if (word == 0x555) {
            if (WorkshopBusyFlag() != 0)
                return true;
            SendLogic(0x196, 0, SoundOfWord((unsigned)wParam) != 0 ? 0 : 1);
        } else if (word == 0x565) {
            if (SoundOfWord((unsigned)wParam) != 0) {
                SendImportedLogic(0x1CB);
            } else {
                SendLogic(0x1CC, 0, 0);
                SendPlainEvent(0x260);
            }
        } else if (word == 0x567)
            SendLogic(0x1BF, 0, 0);
        else
            return true;
        S4R_GuiSound(SOUND_AFTER_EVENT);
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
bool CC_CDECL S4R_Dialog13_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_TEXTS:
        VehicleBusyFlag() = 0;
        S4R_RefreshDialog13Panel();
        return true;
    case MSG_SOUND:
        S4R_GuiSound(SoundOfWord((unsigned)lParam));
        return true;
    case MSG_EVENT: {
        const unsigned word = (unsigned)wParam & WORD_MASK;
        if (word == 0x449)
            SendImportedLogic(0x198);
        else if (word == 0x44A)
            SendImportedLogic(0x194);
        else if (word == 0x44B) {
            if (VehicleBusyFlag() != 0)
                return true;
            SendLogic(0x196, 0, SoundOfWord((unsigned)wParam) != 0 ? 0 : 1);
        } else if (word == 0x472) {
            if (VehicleBusyFlag() != 0)
                return true;
            if (SoundOfWord((unsigned)wParam) != 0) {
                if (VehicleStateType() == 0x15)
                    SendLogic(0x1C4, 0, 0);
                else if (VehicleStateType() == 0x16)
                    SendLogic(0x1C5, 0, 0);
                /* other state types: no event, the sound still plays (the original's jump to the sound) */
            } else {
                SendLogic(0x1CC, 0, 0);
                SendPlainEvent(0x260);
            }
        } else
            return true;
        S4R_GuiSound(SOUND_AFTER_EVENT);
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

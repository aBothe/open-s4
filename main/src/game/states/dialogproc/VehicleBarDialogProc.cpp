/*
 * game/states/dialogproc/VehicleBarDialogProc.cpp - the message procedure of the vehicle bar dialog 0x33 (0x54D7A0; cdecl: msg, wParam, lParam;
 * returns false without the event engine (0xA32A10), otherwise true). Ported from the listing. The original's exception frame only
 * restores fs:[0] on the way out; nothing in the body owns an object that needs unwinding, so the port has no unwind guard.
 *   msg 0 (init): the state (0xA17B6C) becomes 0. The art record of the local player (index at 0x7D19B4 + 48 * local player, record at
 *       0x5FFF04 + 140 * index) gives the images and tooltips of the controls. When the byte 0x7945C8 is 4 or 5 the mode (0xA17B70) is
 *       0 and control 0xFF is hidden; the records of 0xFD and 0xFE come from their second pairs. Otherwise the mode is 1, control 0xFF
 *       is shown and 0xFD, 0xFE, 0xFF take their first pairs. Then control 0xFD is selected, the bar labels are refreshed
 *       (S4R_RefreshVehicleBarLabels) and entry -1 is labelled blank (S4R_SetBarEntryLabels).
 *   msg 1: GUI sound 1 when bit 16 of wParam is set, else 0.
 *   msg 3: the control is the low word of wParam (0xF4..0xFF; others do nothing). 0xF4..0xF9 send a command event (0x1D5, wParam =
 *       the state, lParam 100, 0, 5, -5, 1, -1) when the state is not 0. 0xFD, 0xFE, 0xFF set the state from bit 16 of wParam and
 *       the mode: 0xFD -> 1 or 4, 0xFE -> 3 or 5, 0xFF -> 2 or 0 (mode nonzero or zero); bit 16 clear sets 0. Each of these
 *       and 0xF4..0xF9 ends with GUI sound 2.
 *   msg 5: the control 0xFD, 0xFE or 0xFF labels entry 0, 1 or 2 (not blank); any other control labels entry -1, blank.
 *   msg 6: entry -1, blank.
 *   msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one.
 * All other messages return true.
 */
#include "game/InGameDialogState.hpp"
#include "game/info/CAddVehicleBarInfo.hpp"
#include "msvc6.h"
#include "resources/GuiSound.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "game/states/dialogproc/VehicleBarDialogProc.hpp"
#include "game/CPlayerManager.hpp"
#include "resources/CTextManager.hpp"
#include "engine/GuiDialog.hpp"

namespace {

/* the dialog and its controls */
constexpr engine::GuiDialog DIALOG = engine::GuiDialog::Dialog33;
constexpr int CTRL_FD = 0xFD;
constexpr int CTRL_FE = 0xFE;
constexpr int CTRL_FF = 0xFF;

/* the controls of msg 3 (the low word of wParam) */
constexpr unsigned CTRL_FIRST_EVENT = 0xF4;
constexpr unsigned CTRL_LAST_EVENT = 0xFF;

/* the message numbers */
constexpr int MSG_INIT = 0;
constexpr int MSG_SOUND = 1;
constexpr int MSG_CONTROL = 3;
constexpr int MSG_ENTRY = 5;
constexpr int MSG_ENTRY_NEXT = 6;
constexpr int MSG_TOOLTIP = 8;
constexpr int MSG_TOOLTIP_EXT = 9;

constexpr unsigned WORD_MASK = 0xFFFF;
constexpr unsigned BIT16 = 0x10000;
constexpr int SOUND_ON = 1;
constexpr int SOUND_CLICK = 2;
constexpr int ENTRY_NONE = -1;          /* the entry labelled blank by the init and msg 6 */
constexpr int EVENT_VEHICLE_BAR = 0x1D5; /* the command event sent by msg 3 (meaning not known) */
constexpr int CMD_LPARAM_F4 = 100;
constexpr int CMD_LPARAM_F5 = 0;
constexpr int CMD_LPARAM_F6 = 5;
constexpr int CMD_LPARAM_F7 = -5;
constexpr int CMD_LPARAM_F8 = 1;
constexpr int CMD_LPARAM_F9 = -1;

/* the byte of the bar kind that selects the second set of art pairs in the init (4 or 5) */
constexpr uint8_t KIND_A = 4;
constexpr uint8_t KIND_B = 5;

/* the art record: 140 bytes (35 dwords) per index; the dialog reads the image and tooltip pairs at these dword indexes */
struct VehicleBarArt {
    int32_t dw[35];
};
static_assert(sizeof(VehicleBarArt) == 140, "VehicleBarArt: 140 bytes per record (0x5FFF04 table)");

/* 0x5FFF04: one record per race (guess: the table of the vehicle bar art) */
constexpr VehicleBarArt kArtRecords[5] = {
    {{614, 613, 2248, 2249, 603, 607, 604, 2236, 2237, 602, 610, 605, 2246, 2247, 606, 612, 608, 2232, 2233, 616, 609, 615, 2230, 2231, 617, 0, 0, 0, 0, 0, 0, 0, 0, 0, 966}},
    {{968, 967, 2248, 2249, 960, 962, 961, 2236, 2237, 959, 965, 964, 2246, 2247, 969, 970, 963, 2244, 2245, 972, 971, 973, 2230, 2231, 974, 0, 0, 0, 0, 0, 0, 0, 0, 0, 980}},
    {{982, 981, 2248, 2249, 974, 976, 975, 2236, 2237, 973, 979, 978, 2246, 2247, 983, 984, 977, 2238, 2239, 985, 987, 986, 2230, 2231, 988, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
    {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1016}},
    {{1019, 1018, 2248, 2249, 1000, 1003, 1002, 2236, 2237, 1004, 1007, 1006, 2246, 2247, 1012, 1015, 1014, 298, 299, 1008, 1011, 1010, 2230, 2231, 999, 0, 0, 0, 0, 1, 1, 1, 8, 16, 16}},
};

/* the first dword pairs (image, tooltip) of each control: (first, first + 1) */
constexpr int IMG_FD_A = 0;   /* control 0xFD, first pair of the images */
constexpr int TIP_FD_A = 2;   /* control 0xFD, first pair of the tooltips */
constexpr int IMG_FF_A = 5;   /* control 0xFF, first pair of the images */
constexpr int TIP_FF_A = 7;   /* control 0xFF, first pair of the tooltips */
constexpr int IMG_FE_A = 10;  /* control 0xFE, first pair of the images */
constexpr int TIP_FE_A = 12;  /* control 0xFE, first pair of the tooltips */
constexpr int IMG_FD_B = 15;  /* control 0xFD, second set (kind 4 or 5) of the images */
constexpr int TIP_FD_B = 17;  /* control 0xFD, second set of the tooltips */
constexpr int IMG_FE_B = 20;  /* control 0xFE, second set of the images */
constexpr int TIP_FE_B = 22;  /* control 0xFE, second set of the tooltips */

/* the state of the bar (0xA17B6C; written by the init and msg 3, read by msg 3 and the command event) */
int32_t &BarState() { return ::game::InGameDialogState::Instance().vehicleBarState; }
/* the kind byte of the vehicle that selects the bar's controls (0x7945C8; the name is a guess from its use in InitDialog) */
uint8_t &VehicleKindByte() { return ::game::info::CAddVehicleBarInfo::Instance().entries[0].kind; }
/* the mode byte of the bar (0xA17B70; 0 or 1, set by the init) */

engine::IGuiEngine *Gui() { return engine::IGuiEngine::Current(); }

/* 1 when bit 16 of the word is set, else 0 */
int Bit16(unsigned word)
{
    return (word & BIT16) ? 1 : 0;
}

/* the art record of an index (index from the player table); the table is read only */
const VehicleBarArt &ArtRecord(int32_t index)
{
    return kArtRecords[index];
}

/* the art index of a player (the first dword of its 48-byte record in the player table) */
int32_t &PlayerArtIndexOf(uint32_t player)
{
    return ::game::CPlayerManager::Info(static_cast<int>(player)).race;
}

/* the art index of the local player */
int32_t PlayerArtIndex()
{
    const int32_t player = ::game::CPlayerManager::LocalPlayer();
    return PlayerArtIndexOf(static_cast<uint32_t>(player));
}

/* the images of the control: the pair at dword 'first' (lower address first, as the original pushes them) */
void SetArtImages(engine::IGuiEngine *gui, int ctrl, const VehicleBarArt &art, int first)
{
    gui->SetImages(DIALOG, ctrl, art.dw[first], art.dw[first + 1]);
}

/* the tooltip of the control: the pair at dword 'first' */
void SetArtTooltip(engine::IGuiEngine *gui, int ctrl, const VehicleBarArt &art, int first)
{
    gui->SetTooltipID(DIALOG, ctrl, art.dw[first], art.dw[first + 1]);
}

/* a command event 0x1D5 with the state as wParam, the given lParam and the sender 0 (the original's CEvn_Logic) */
void SendCommand(int32_t state, int32_t lParam)
{
    engine::CEvn_Logic ev(EVENT_VEHICLE_BAR, static_cast<unsigned>(state), 0);
    ev.lParam = static_cast<unsigned>(lParam);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* msg 0: the art and the visibility of the controls, then the selection and the labels */
void InitDialog()
{
    engine::IGuiEngine *gui = Gui();
    BarState() = 0;
    const int32_t index = PlayerArtIndex();
    const uint8_t kind = VehicleKindByte();
    const VehicleBarArt &art = ArtRecord(index);
    if (kind == KIND_A || kind == KIND_B) {
        ::GuiRefreshDialogs::VehicleBarMode() = 0;
        gui->SetControlVisibility(DIALOG, CTRL_FF, false);
        SetArtImages(gui, CTRL_FD, art, IMG_FD_B);
        SetArtTooltip(gui, CTRL_FD, art, TIP_FD_B);
        SetArtImages(gui, CTRL_FE, art, IMG_FE_B);
        SetArtTooltip(gui, CTRL_FE, art, TIP_FE_B);
    } else {
        ::GuiRefreshDialogs::VehicleBarMode() = 1;
        gui->SetControlVisibility(DIALOG, CTRL_FF, true);
        SetArtImages(gui, CTRL_FD, art, IMG_FD_A);
        SetArtTooltip(gui, CTRL_FD, art, TIP_FD_A);
        SetArtImages(gui, CTRL_FE, art, IMG_FE_A);
        SetArtTooltip(gui, CTRL_FE, art, TIP_FE_A);
        SetArtImages(gui, CTRL_FF, art, IMG_FF_A);
        SetArtTooltip(gui, CTRL_FF, art, TIP_FF_A);
    }
    gui->SelectControl(DIALOG, CTRL_FD, true);
    S4R_RefreshVehicleBarLabels();
    S4R_SetBarEntryLabels(ENTRY_NONE, true);
}

/* msg 3 for the control 0xF4..0xFF (the low word) with wParam (bit 16 is the on flag) */
void ControlEvent(unsigned control, unsigned wParam)
{
    if (control < CTRL_FIRST_EVENT || control > CTRL_LAST_EVENT)
        return;
    const int32_t state = BarState();
    switch (control) {
    case 0xF4: if (state != 0) SendCommand(state, CMD_LPARAM_F4); break;
    case 0xF5: if (state != 0) SendCommand(state, CMD_LPARAM_F5); break;
    case 0xF6: if (state != 0) SendCommand(state, CMD_LPARAM_F6); break;
    case 0xF7: if (state != 0) SendCommand(state, CMD_LPARAM_F7); break;
    case 0xF8: if (state != 0) SendCommand(state, CMD_LPARAM_F8); break;
    case 0xF9: if (state != 0) SendCommand(state, CMD_LPARAM_F9); break;
    case 0xFD:
        if (Bit16(wParam)) BarState() = ::GuiRefreshDialogs::VehicleBarMode() != 0 ? 1 : 4;
        else BarState() = 0;
        S4R_GuiSound(SOUND_CLICK);
        return;
    case 0xFE:
        if (Bit16(wParam)) BarState() = ::GuiRefreshDialogs::VehicleBarMode() != 0 ? 3 : 5;
        else BarState() = 0;
        S4R_GuiSound(SOUND_CLICK);
        return;
    case 0xFF:
        if (Bit16(wParam)) BarState() = ::GuiRefreshDialogs::VehicleBarMode() != 0 ? 2 : 0;
        else BarState() = 0;
        S4R_GuiSound(SOUND_CLICK);
        return;
    default:
        return; /* 0xFA..0xFC: nothing */
    }
    S4R_GuiSound(SOUND_CLICK);
}

/* msg 5 (and 6 for the default): the entry of the control, not blank; any other control labels entry -1 blank */
void EntryLabel(unsigned control)
{
    switch (control) {
    case CTRL_FD: S4R_SetBarEntryLabels(0, false); break;
    case CTRL_FE: S4R_SetBarEntryLabels(1, false); break;
    case CTRL_FF: S4R_SetBarEntryLabels(2, false); break;
    default: S4R_SetBarEntryLabels(ENTRY_NONE, true); break;
    }
}

/* msg 8 / 9: the tooltip of lParam (the empty text for -1), the plain or the extended one */
void SetTooltipOf(int lParam, bool extended)
{
    const char *text = (lParam == ENTRY_NONE)
        ? engine::IGuiEngine::EmptyText()
        : resources::CTextManager::Current()->GetText(lParam);
    if (extended)
        Gui()->SetTooltipExt(text);
    else
        Gui()->SetTooltip(text);
}

} // namespace

/* 0x54D7A0 (cdecl; the vehicle bar dialog 0x33; see the header comment above for the messages). */
bool CC_CDECL S4R_VehicleBarDialogProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case MSG_INIT:
        InitDialog();
        break;
    case MSG_SOUND:
        S4R_GuiSound(Bit16(static_cast<unsigned>(wParam)) ? SOUND_ON : 0);
        break;
    case MSG_CONTROL:
        ControlEvent(static_cast<unsigned>(wParam) & WORD_MASK, static_cast<unsigned>(wParam));
        break;
    case MSG_ENTRY:
        EntryLabel(static_cast<unsigned>(wParam) & WORD_MASK);
        break;
    case MSG_ENTRY_NEXT:
        S4R_SetBarEntryLabels(ENTRY_NONE, true);
        break;
    case MSG_TOOLTIP:
        SetTooltipOf(lParam, false);
        break;
    case MSG_TOOLTIP_EXT:
        SetTooltipOf(lParam, true);
        break;
    default:
        break;
    }
    return true;
}

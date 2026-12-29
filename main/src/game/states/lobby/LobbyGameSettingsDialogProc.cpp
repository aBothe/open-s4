/* game/states/lobby/LobbyGameSettingsDialogProc.cpp - the message procedure of the network game settings dialog (0x53A540;
 * cdecl, msg, wParam, lParam; returns false only without the event engine (0xA32A10), otherwise true). The dialog is opened by
 * CStateLobbyGameSettings::OpenDialog (0x4CF330). The original's SEH frame guards only CEvn_Event objects, which have no
 * destructor, so no unwinding is reproduced.
 *
 * Globals of the procedure that have no name yet (accessors below, with their addresses):
 *   0x661518 the selected slot (SelectedSlot), -1 until the first click or open
 *   0xA15860 the click gate (ClickGate): 0 after the settings' slot-disable click, 1 while the dialog is open
 *   0xA1585A the open-in-progress flag (OpenBusy), set while msg 0 runs
 *   0x7B7672 a byte that the init checks with SkipApply (its meaning is not known)
 *   0xA15854 the line count of the list at 0xA0BB90 (LineTopLimit; the name is a guess)
 *
 * Messages (GuiEngine2): 0 open: the init (0x53A2C0) and the redraw (0x5394C0), both with OpenBusy set.
 * 1 hover: GUI sound 1 when bit 16 of wParam is set (not while OpenBusy). 2 and 4: the text control 0x869 (see OnTextInput).
 * 3 click: OnClick. 8 and 9: the tooltips (plain and ext) of the text id lParam (-1: the empty text). 10 wheel: the line
 * list's top moves by one (see ScrollLines). 11 close: the event 0x78.
 * Before every message but 0 the selected slot is resolved when it is negative, and the click gate must be set.
 */
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/CLineList.hpp"
#include "game/net/CGameHost.hpp"
#include "game/net/CNetGame.hpp"
#include "game/states/DialogProcHelpers.hpp"
#include "game/states/lobby/CStateLobbyGameSettings.hpp"
#include "game/states/lobby/LobbyGameSettingsDialogProc.hpp"
#include "game/GuiRefresh.hpp"

namespace dp = ::game::states::dialogproc;

namespace {

/* the original function the procedure calls at its address (not rebuilt yet) */
using LobbyRedrawFn = void(CC_CDECL *)(); /* 0x5394C0 (cdecl, no arguments): the redraw of the settings dialog */

const uintptr_t kLobbyRedrawAddr = 0x005394C0u;

/* the dialog's controls (the page is CStateLobbyGameSettings::PageDialog) */
constexpr unsigned kCtrlLocalToggle = 0x8C4;      /* the local player's toggle: the event 0x56 and the local index */
constexpr unsigned kCtrlDisableSlots = 0x85E;     /* disables the slot controls of the players that are not present */
constexpr unsigned kCtrlEvent4D = 0x85D;          /* sound, then event 0x4D */
constexpr unsigned kCtrlTextInput = 0x869;        /* the text field: its text is sent as event 0x26, then it is cleared */
constexpr unsigned kCtrlSlotFirst = 0x86B;        /* 0x86B..0x872: the eight slot buttons */
constexpr unsigned kCtrlSlotLast = 0x872;
constexpr unsigned kCtrlEvent57First = 0x8AE;     /* 0x8AE..0x8B5: event 0x57 with wParam = the slot 0..7 and lParam 0 (listing 0x53B09B..) */
constexpr unsigned kCtrlEvent57Last = 0x8B5;
constexpr unsigned kCtrlEvent58First = 0x8B6;     /* 0x8B6..0x8BD: event 0x58 with wParam = the slot 0..7 and lParam 0 (listing 0x53B4BE..) */
constexpr unsigned kCtrlEvent58Last = 0x8BD;
constexpr unsigned kCtrlTopDown = 0x8BE;          /* the line list's top, one line up */
constexpr unsigned kCtrlTopUp = 0x8BF;            /* the line list's top, one line down */
constexpr unsigned kCtrlSelectFirst = 0x8D9;      /* 0x8D9..0x8E0: select slot 0..7 */
constexpr unsigned kCtrlSelectLast = 0x8E0;

constexpr int kSlotCount = 9;                     /* the settings' per-slot arrays (m_21c and the others) have nine entries */
constexpr int kPlayerCount = 8;                   /* the controls and the slot buttons are for eight players */

constexpr unsigned kEventSlotOpen = 0x51;         /* the event of a slot button that takes the slot */
constexpr unsigned kEventSlotClick = 0x1F58;      /* the event of a slot button that only refreshes */

/* a pair of controls of one slot: the disable of the slot controls (0x85E) */
struct SlotPairCtrl {
    unsigned first;
    unsigned second;
};

/* the controls of the event lines 0x884..0x88B: the event type, and wParam (the lParam is the selected slot) */
struct SlotEventCtrl {
    unsigned ctrl;
    unsigned type;
    unsigned wParam;
};

constexpr SlotEventCtrl kSlotEvents[8] = {
    {0x884, 0x52, 1}, {0x885, 0x52, 0}, {0x886, 0x53, 1}, {0x887, 0x53, 0},
    {0x888, 0x54, 1}, {0x889, 0x54, 0}, {0x88A, 0x55, 1}, {0x88B, 0x55, 0},
};

/* the GUI engine's control ids of the procedure's pages */
int32_t Page() { return ::GuiRefresh::SettingsPageDialog(); }
::engine::IGuiEngine *Gui() { return ::engine::IGuiEngine::Current(); }

/* the settings object (0x7B65C0); the procedure reads it without a check where the original does not check */
::game::CGameSettings *Settings() { return ::game::CGameSettings::Current(); }

/* CEvn_Event(type, wParam, lParam) sent to the event engine (the constructor sets the engine's current handle as extra) */
void Send(unsigned type, unsigned wParam, unsigned lParam)
{
    ::engine::CEvn_Event ev(type, wParam, lParam);
    ::engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the redraw of the settings dialog (0x5394C0) */
void Redraw()
{
    reinterpret_cast<LobbyRedrawFn>(kLobbyRedrawAddr)();
}

/* the GUI click sound */
void ClickSound()
{
    S4R_GuiSound(dp::SOUND_CLICK);
}

/* the slot m_21c[index] of the settings. The index is the local player (-1 without a session): the original then writes the
 * dword before the array (the addOnFlags byte and its padding), which this reproduces by the same index. */
int32_t &Entry21c(::game::CGameSettings *settings, int index)
{
    return settings->m_21c[index];
}

/* the local player's index (0x4F1530), as an int */
int LocalPlayer()
{
    return ::game::CGameSettings::FindLocalPlayerIndex();
}

/* the value of the slot that the host is at the local address: 0x57B360 on the host, or 0x100007F (127.0.0.1) without a host
 * flag. Only called when the local index is 0. */
bool IsLocalSlotZero()
{
    ::game::CGameSettings *settings = Settings();
    if (settings == nullptr)
        return false;
    const unsigned address = static_cast<unsigned>(settings->m_address[0]);
    ::game::net::CNetGame *net = ::game::net::CNetGame::Current();
    if (net->usesNetwork == 0)
        return address == 0x0100007Fu;
    return net->host->IsLocalAddress(address);
}

/* the selected slot when it is negative (the init at the start of every message but 0): the local player's index is taken
 * when it is positive, or when SkipApply is clear or the byte at 0x7B7672 is set; with index 0 it depends on IsLocalSlotZero. */
void ResolveSelectedSlot()
{
    const int local = LocalPlayer();
    bool store = false;
    if (local > 0)
        store = true;
    else if (::game::states::lobby::CStateLobbyGameSettings::SkipApply() == 0 || ::game::states::lobby::CStateLobbyGameSettings::SkipFlag7672() != 0)
        store = true;
    else if (local < 0)
        store = false;
    else
        store = IsLocalSlotZero();
    if (!store)
        return;
    ::game::states::lobby::CStateLobbyGameSettings::SelectedSlot() = local;
    if (local >= 0)
        Redraw();
}

/* the message 0: the init (0x53A2C0), then the redraw, both with the open flag set */
void OnOpen()
{
    ::game::states::lobby::CStateLobbyGameSettings::OpenBusy() = 1;
    ::game::states::lobby::CStateLobbyGameSettings::OpenDialogInit(); /* 0x53A2C0 (CStateLobbyGameSettings_OpenInit.cpp) */
    Redraw();
    ::game::states::lobby::CStateLobbyGameSettings::OpenBusy() = 0;
}

/* the text field 0x869 (a click): its text goes out as event 0x26 when it is not null; the field is cleared and selected */
void OnTextInput()
{
    const char *text = Gui()->GetText(Page(), kCtrlTextInput);
    if (text != nullptr)
        Send(0x26, static_cast<unsigned>(reinterpret_cast<uintptr_t>(text)), 0);
    Gui()->SetText(Page(), kCtrlTextInput, ::engine::IGuiEngine::EmptyText());
    Gui()->SelectControl(Page(), kCtrlTextInput, true);
}

/* the click on 0x85E: the gate is cleared, the local toggle and the slot controls of the players that are not present are
 * disabled (the pair of slot i when its m_1a0 byte is 0), then the click sound and event 0x4E */
void OnDisableSlots()
{
    ::game::states::lobby::CStateLobbyGameSettings::ClickGate() = 0;
    Gui()->EnableControl(Page(), kCtrlLocalToggle, false);
    ::game::CGameSettings *settings = Settings();
    for (int slot = 0; slot < kPlayerCount; slot++) {
        if (settings->m_1a0[slot] != 0)
            continue;
        const SlotPairCtrl pair = {0x8AEu + static_cast<unsigned>(slot), 0x8B6u + static_cast<unsigned>(slot)};
        Gui()->EnableControl(Page(), static_cast<int>(pair.first), false);
        Gui()->EnableControl(Page(), static_cast<int>(pair.second), false);
    }
    ClickSound();
    Send(0x4E, 0, 0);
}

/* the click on 0x8C4: the local player's slot is cleared from the list of the slots (every entry that equals it becomes -1),
 * the event 0x1F58 goes out with the local index twice, the local index is stored at +0x4A5, then event 0x56 with bit 16 of
 * wParam, then the click sound. */
void OnLocalToggle(unsigned wParam)
{
    const int local = LocalPlayer();
    ::game::CGameSettings *settings = Settings();
    for (int k = 0; k < kSlotCount; k++) {
        if (Entry21c(settings, k) == local)
            Entry21c(settings, k) = -1;
    }
    Entry21c(settings, local) = -1;
    Send(kEventSlotClick, static_cast<unsigned>(local), static_cast<unsigned>(local));
    settings = Settings();
    settings->m_localPlayerIndex = static_cast<uint8_t>(LocalPlayer());
    Send(0x56, static_cast<unsigned>(dp::Bit16(wParam)), 0);
    ClickSound();
}

/* the click on a slot button 0x86B + slot (the local index is the player whose button it is when it is the slot). */
void OnSlotButton(int slot)
{
    const int local = LocalPlayer();
    ::game::CGameSettings *settings = Settings();
    bool dirty = false;
    if (local == slot) {
        for (int k = 0; k < kSlotCount; k++) {
            if (Entry21c(settings, k) == local)
                Entry21c(settings, k) = -1;
        }
        Entry21c(settings, local) = -1;
    } else if (settings->m_isSavegame == 0) {
        dirty = settings->m_1a0[slot] != 0 || settings->m_playerType[slot] != 1;
        if (settings->m_isComputerSlot[slot] == 0)
            Entry21c(settings, local) = slot;
    }
    settings = Settings();
    if (dirty || Entry21c(settings, slot) == local) {
        /* the slot is taken: the selected slot, event 0x51 (local, slot), both entries become -1, then the click sound */
        ::game::states::lobby::CStateLobbyGameSettings::SelectedSlot() = slot;
        Send(kEventSlotOpen, static_cast<unsigned>(local), static_cast<unsigned>(slot));
        Entry21c(settings, local) = -1;
        Entry21c(settings, slot) = -1;
        ClickSound();
        return;
    }
    /* otherwise event 0x1F58 (local, slot), the redraw, then the click sound */
    Send(kEventSlotClick, static_cast<unsigned>(local), static_cast<unsigned>(slot));
    Redraw();
    ClickSound();
}

/* the line list's top moves by delta (the list is the shared CLineList at 0xA0BB90, 0x538EE0), then the click sound */
void ScrollLines(int delta)
{
    S4R_CLineList_SetTop(&::game::CLineList::Shared(), ::game::states::lobby::CStateLobbyGameSettings::LineTopLimit() + delta);
    ClickSound();
}

/* a click (msg 3): the low word of wParam is the control. Unlisted controls do nothing. */
void OnClick(unsigned wParam)
{
    const unsigned ctrl = wParam & dp::WORD_MASK;
    if (ctrl == kCtrlEvent4D) {
        ClickSound();
        Send(0x4D, 0, 0);
        return;
    }
    if (ctrl == kCtrlDisableSlots) {
        OnDisableSlots();
        return;
    }
    if (ctrl == kCtrlLocalToggle) {
        OnLocalToggle(wParam);
        return;
    }
    if (ctrl == kCtrlTextInput) {
        OnTextInput();
        return;
    }
    if (ctrl >= kCtrlSlotFirst && ctrl <= kCtrlSlotLast) {
        OnSlotButton(static_cast<int>(ctrl - kCtrlSlotFirst));
        return;
    }
    for (const SlotEventCtrl &entry : kSlotEvents) {
        if (entry.ctrl == ctrl) {
            Send(entry.type, entry.wParam, static_cast<unsigned>(::game::states::lobby::CStateLobbyGameSettings::SelectedSlot()));
            ClickSound();
            return;
        }
    }
    if (ctrl >= kCtrlEvent57First && ctrl <= kCtrlEvent57Last) {
        Send(0x57, ctrl - kCtrlEvent57First, 0);
        ClickSound();
        return;
    }
    if (ctrl >= kCtrlEvent58First && ctrl <= kCtrlEvent58Last) {
        Send(0x58, ctrl - kCtrlEvent58First, 0);
        ClickSound();
        return;
    }
    if (ctrl == kCtrlTopDown) {
        ScrollLines(-1);
        return;
    }
    if (ctrl == kCtrlTopUp) {
        ScrollLines(1);
        return;
    }
    if (ctrl >= kCtrlSelectFirst && ctrl <= kCtrlSelectLast) {
        ClickSound();
        ::game::states::lobby::CStateLobbyGameSettings::SelectedSlot() = static_cast<int32_t>(ctrl - kCtrlSelectFirst);
        Redraw();
    }
}

} // namespace

/* 0x53A540 (see the header). The message numbers are the GuiEngine2 events of dp (MSG_*), 0 to 11. */
bool CC_CDECL S4R_LobbyGameSettingsDialogProc(int msg, int wParam, int lParam)
{
    if (::engine::IEventEngine::Current() == nullptr)
        return false;
    if (msg == dp::MSG_TEXTS) {
        OnOpen();
        return true;
    }
    if (::game::states::lobby::CStateLobbyGameSettings::SelectedSlot() < 0)
        ResolveSelectedSlot();
    if (::game::states::lobby::CStateLobbyGameSettings::ClickGate() == 0)
        return true;
    if (static_cast<unsigned>(msg) > 11)
        return true;
    const unsigned word = static_cast<unsigned>(wParam);
    switch (msg) {
    case dp::MSG_SOUND:                        /* 1: the hover sound, when bit 16 is set and the dialog is not opening */
        if (::game::states::lobby::CStateLobbyGameSettings::OpenBusy() == 0 && dp::Bit16(word) != 0)
            S4R_GuiSound(1);
        return true;
    case 2:                                    /* 2: the hover sound of the text field */
        if ((word & dp::WORD_MASK) == kCtrlTextInput)
            S4R_GuiSound(1);
        return true;
    case 3:                                    /* 3: a click */
        OnClick(word);
        return true;
    case 4:                                    /* 4: the text field is cleared */
        if ((word & dp::WORD_MASK) == kCtrlTextInput)
            Gui()->SetText(Page(), kCtrlTextInput, ::engine::IGuiEngine::EmptyText());
        return true;
    case dp::MSG_TOOLTIP:                      /* 8: the plain tooltip */
        dp::SetTooltipOf(lParam, false);
        return true;
    case dp::MSG_TOOLTIP_EXT:                  /* 9: the extended tooltip */
        dp::SetTooltipOf(lParam, true);
        return true;
    case 10: {                                 /* 10: the wheel: the high word is the signed delta */
        const int16_t delta = static_cast<int16_t>(word >> 16);
        if (delta > 0)
            ScrollLines(-1);
        else if (delta < 0)
            ScrollLines(1);
        return true;
    }
    case 11:                                   /* 11: the close event */
        Send(0x78, 0, 0);
        return true;
    default:                                   /* 5, 6, 7 */
        return true;
    }
}

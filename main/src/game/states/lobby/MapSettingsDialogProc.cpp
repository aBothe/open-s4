/* game/states/lobby/MapSettingsDialogProc.cpp - 0x53DC40, the GUI dialog procedure of the map settings (CStateLobbyMapSettings::Open
 * passes it to OpenDialog). cdecl, three arguments (cmd, wParam, lParam), returns bool: false only when the event engine (0xA32A10)
 * does not exist, otherwise true. The cmd values 0..11 come from the switch at 0x53EC18; a cmd 3 is a control command whose id is
 * LOWORD(wParam) - 0x96F (0..0x5D) and whose action is found through the index table at 0x53ECD0 (33 = nothing).
 * The original's SEH try states (the stores to [esp+0x498]) and the temporaries' destructors are not reproduced: the only
 * temporaries are the game name strings, released here. Written from the listing; not built or run. */
#include "s4.h"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "addons/CAddOn.hpp"
#include "addons/CMissionCD2.hpp"
#include "game/EventSettlerSend.hpp"
#include "game/states/DialogProcHelpers.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "game/states/lobby/CStateLobbyMapSettings.hpp"
#include "msvc6_crt.h"
#include "msvc6_string.h"
#include "msvc6_msvcp.h"
#include "game/GuiRefreshRandomMapParameters.hpp"
#include "game/AddOnFlags.hpp"

namespace {

using ::game::states::lobby::CStateLobbyMapSettings;
using ::game::states::addons::CStateMDRandomMapParameters;
using ::game::states::dialogproc::Bit16;
using ::game::states::dialogproc::SendPlainEvent;
using ::game::states::dialogproc::SetTooltipOf;

constexpr int SOUND_CLICK_2 = 2;        /* GuiSound 2: the click */
constexpr unsigned CMD3_FIRST_ID = 0x96F; /* the first control id of the cmd 3 table */
constexpr unsigned CMD3_TABLE_SIZE = 0x5E;
constexpr int CMD3_NONE = 33;           /* index of the entries that do nothing */

/* the index table of the cmd 3 control ids (byte table at 0x53ECD0, 94 entries) */
const uint8_t kCmd3Index[CMD3_TABLE_SIZE] = {
    0, 33, 1, 2, 3, 4, 5, 6, 7, 33, 33, 33, 33, 33, 33, 33,
    8, 9, 10, 33, 33, 33, 33, 33, 33, 33, 11, 12, 33, 33, 13, 14,
    33, 33, 15, 16, 17, 33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 33,
    33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 18, 19, 20, 21,
    22, 23, 33, 33, 33, 33, 33, 33, 24, 25, 26, 27, 28, 29, 33, 33,
    33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 30, 33, 31, 32,
};

/* the option flag byte (0xA15880) and its copy (0x7B7750, not named elsewhere) */
/* the value sent by cmd 11 (0xA1587C, cleared by cmd 0) */
uint32_t &SentValue() { return GAME_VAR(uint32_t, 0x00A1587C); }

/* a CEvn_Event of the type with wParam and lParam, sent to the event engine (the engine is checked by the caller) */
void SendEvent(unsigned type, unsigned wParam, unsigned lParam)
{
    ::engine::CEvn_Event ev(type, wParam, lParam);
    ::engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the list scrolls one row up when it is not at the top (sound, then the list is redrawn) */
void ScrollListUp()
{
    if (CStateLobbyMapSettings::ListScroll() <= 0)
        return;
    CStateLobbyMapSettings::ListScroll() -= 1;
    S4R_GuiSound(SOUND_CLICK_2);
    CStateLobbyMapSettings::RefreshList();
}

/* the list scrolls one row down while the last visible row is not the last entry (ListScroll + 7 < Count) */
void ScrollListDown()
{
    if (CStateLobbyMapSettings::ListScroll() + 7 >= CStateLobbyMapSettings::Count())
        return;
    CStateLobbyMapSettings::ListScroll() += 1;
    S4R_GuiSound(SOUND_CLICK_2);
    CStateLobbyMapSettings::RefreshList();
}

/* cmd 2 with the game name edit (control 0x994): the text of the control becomes the wide game name */
void SetGameNameFromEdit(int wParam)
{
    if ((static_cast<unsigned>(wParam) & 0xFFFF) != 0x994)
        return;
    S4R_GuiSound(SOUND_CLICK_2);
    ::engine::IGuiEngine *gui = ::engine::IGuiEngine::Current();
    const char *text = gui->GetText(::game::states::menus::CStateMainMenu::CurrentDialog(), 0x994);
    if (text == nullptr)
        return;
    wchar_t wbuf[0x100];
    crt_mbstowcs(wbuf, text, 0x100);
    const unsigned n = static_cast<unsigned>(crt_wcslen(wbuf));
    CStateMDRandomMapParameters::GameName().Assign(wbuf, n);
    S4R_GuiSound(SOUND_CLICK_2);
}

/* cmd 3, index 10 (0x53E01F): the option flag is copied; with the flag and Arg() set, the game name gets the prefix "(Troja) "
 * (the original's operator+ into a temporary, then assign of the whole temporary); the name is limited to 0x20 characters
 * (exactly 0x1F is padded with one NUL, longer names are cut); then the click sound and the event 0x40 */
void OptionNameAndEvent40()
{
    ::game::states::addons::CStateMDRandomMapParameters::ButtonFlags() = ::AddOnFlags::Bits();
    if (::AddOnFlags::Bits() != 0 && ::GuiRefreshRandomMapParameters::Byte76EC() != 0) {
        msvc6::MsvcWString temp;
        temp.InitEmpty();
        msvcp_wstring_concat_cstr(&temp, L"(Troja) ", &CStateMDRandomMapParameters::GameName());
        MSVCP60_WAssignStr(&CStateMDRandomMapParameters::GameName(), &temp, 0, MSVCP60_Wnpos);
        temp.Free();
    }

    msvc6::MsvcWString &name = CStateMDRandomMapParameters::GameName();
    if (name.len >= 0x1F) {
        if (name.len == 0x1F) {
            wchar_t buf[0x20];
            for (unsigned i = 0; i < 0x1F; ++i)
                buf[i] = name.ptr[i];
            buf[0x1F] = 0;
            name.Assign(buf, 0x20);
        } else {
            MSVCP60_WErase(&name, 0x20, MSVCP60_Wnpos);
        }
    }
    S4R_GuiSound(SOUND_CLICK_2);
    SendPlainEvent(0x40);
}

/* the action of the cmd 3 index (the listing's target of each index); wParam is the full word of the message */
void Cmd3Action(int idx, int wParam)
{
    switch (idx) {
    case 0: { /* 0x53DF2A: the flag is set when one of the two add-ons is available; event 0x3F */
        const bool on = ::addons::CAddOn::Current()->IsAvailable() || ::addons::CMissionCD2::Current()->IsAvailable();
        ::AddOnFlags::Bits() = on ? static_cast<uint8_t>(::AddOnFlags::Bits() | 1) : static_cast<uint8_t>(::AddOnFlags::Bits() & 0xFE);
        SendPlainEvent(0x3F);
        break;
    }
    case 1: case 2: case 3: case 4: case 5: case 6: case 7: /* 0x53DFCC..0x53E01A: the settler event 0x47 with 0..6 */
        ::game::S4R_SendSettlerEvent47(static_cast<uint32_t>(idx - 1));
        break;
    case 8: /* 0x53DD51: list up */
        ScrollListUp();
        break;
    case 9: /* 0x53DD81: list down */
        ScrollListDown();
        break;
    case 10: /* 0x53E01F */
        OptionNameAndEvent40();
        break;
    case 11: /* 0x53E13C */
        S4R_GuiSound(SOUND_CLICK_2);
        SendEvent(0x44, 1, 0);
        break;
    case 12: /* 0x53E1B9 */
        S4R_GuiSound(SOUND_CLICK_2);
        SendPlainEvent(0x44);
        break;
    case 13: /* 0x53E232 */
        S4R_GuiSound(SOUND_CLICK_2);
        SendEvent(0x43, 1, 0);
        break;
    case 14: /* 0x53E2AF */
        S4R_GuiSound(SOUND_CLICK_2);
        SendPlainEvent(0x43);
        break;
    case 15: /* 0x53E328: only in multiplayer mode (IsMulti != 0) */
        if (CStateLobbyMapSettings::IsMulti() == 0)
            break;
        CStateLobbyMapSettings::ListScroll() = 0;
        SendPlainEvent(0x41);
        break;
    case 16: /* 0x53E39F: IsMulti != 1 */
        if (CStateLobbyMapSettings::IsMulti() == 1)
            break;
        CStateLobbyMapSettings::ListScroll() = 0;
        SendEvent(0x41, 1, 0);
        break;
    case 17: /* 0x53E403: IsMulti != 2 */
        if (CStateLobbyMapSettings::IsMulti() == 2)
            break;
        CStateLobbyMapSettings::ListScroll() = 0;
        SendEvent(0x41, 2, 0);
        break;
    case 18: /* 0x53E4D1 (also reached by fall-through from index 31) */
        SendPlainEvent(0x48);
        break;
    case 19: SendEvent(0x48, 1, 0); break; /* 0x53E527 */
    case 20: SendEvent(0x48, 2, 0); break; /* 0x53E590 */
    case 21: SendEvent(0x48, 3, 0); break; /* 0x53E5F9 */
    case 22: SendEvent(0x48, 4, 0); break; /* 0x53E662 */
    case 23: SendEvent(0x48, 5, 0); break; /* 0x53E6CB */
    case 24: /* 0x53E734 */
        S4R_GuiSound(SOUND_CLICK_2);
        SendPlainEvent(0x45);
        break;
    case 25: /* 0x53E7AC */
        S4R_GuiSound(SOUND_CLICK_2);
        SendEvent(0x45, 1, 0);
        break;
    case 26: /* 0x53E829 */
        S4R_GuiSound(SOUND_CLICK_2);
        SendPlainEvent(0x46);
        break;
    case 27: /* 0x53E8A2 */
        S4R_GuiSound(SOUND_CLICK_2);
        SendEvent(0x46, 1, 0);
        break;
    case 28: /* 0x53E91F */
        S4R_GuiSound(SOUND_CLICK_2);
        SendPlainEvent(0x42);
        break;
    case 29: /* 0x53E998 */
        S4R_GuiSound(SOUND_CLICK_2);
        SendEvent(0x42, 1, 0);
        break;
    case 30: /* 0x53EA15: event 0x49 with the bit 16 of wParam, then the click sound */
        SendEvent(0x49, Bit16(static_cast<unsigned>(wParam)), 0);
        S4R_GuiSound(SOUND_CLICK_2);
        break;
    case 31: /* 0x53E47F: event 0x1B69, then falls into index 18 (event 0x48) */
        SendPlainEvent(0x1B69);
        SendPlainEvent(0x48);
        break;
    case 32: { /* 0x53DE60: both add-ons must exist; the flag follows bit 16 of wParam; event 0x4B with the flag */
        if (::addons::CAddOn::Current() == nullptr || ::addons::CMissionCD2::Current() == nullptr)
            break;
        if (!::addons::CAddOn::Current()->IsAvailable() && !::addons::CMissionCD2::Current()->IsAvailable())
            break;
        const bool on = ((static_cast<unsigned>(wParam) >> 16) & 1) != 0;
        ::AddOnFlags::Bits() = on ? static_cast<uint8_t>(::AddOnFlags::Bits() | 1) : static_cast<uint8_t>(::AddOnFlags::Bits() & 0xFE);
        SendEvent(0x4B, ::AddOnFlags::Bits(), 0);
        break;
    }
    default: /* CMD3_NONE */
        break;
    }
}

} /* namespace */

/* 0x53DC40 (cdecl, three arguments; plain ret; returns al). Dispatch on cmd (the first argument): 0 opens the setup (InitGameSetupDialog)
 * and refreshes the dialog, 1 is a click sound, 2 sets the game name from the edit, 3 is a control command, 8 and 9 are the tooltips,
 * 10 scrolls the list by the wheel, 11 sends the settler event 0x47 with the value. The other cmd values do nothing. */
bool CC_CDECL S4R_MapSettingsDialogProc(int cmd, int wParam, int lParam)
{
    if (::engine::IEventEngine::Current() == nullptr)
        return false;

    switch (static_cast<unsigned>(cmd)) {
    case 0: /* 0x53DC99 */
        SentValue() = 0;
        CStateLobbyMapSettings::ListScroll() = 0;
        CStateLobbyMapSettings::ListRedrawing() = 1;
        S4R_InitGameSetupDialog();
        CStateLobbyMapSettings::RefreshDialog();
        CStateLobbyMapSettings::ListRedrawing() = 0;
        break;
    case 1: /* 0x53DDA0: the click sound of the bit 16 of wParam, unless the list is being redrawn */
        if (CStateLobbyMapSettings::ListRedrawing() == 0)
            S4R_GuiSound(Bit16(static_cast<unsigned>(wParam)));
        break;
    case 2: /* 0x53EADF */
        SetGameNameFromEdit(wParam);
        break;
    case 3: { /* 0x53DE2D: control commands; LOWORD(wParam) - 0x96F selects the entry of the index table */
        const unsigned k = (static_cast<unsigned>(wParam) & 0xFFFF) - CMD3_FIRST_ID;
        if (k >= CMD3_TABLE_SIZE)
            break;
        const int idx = kCmd3Index[k];
        if (idx == CMD3_NONE)
            break;
        Cmd3Action(idx, wParam);
        break;
    }
    case 8: /* 0x53DCC1: the tooltip of the text lParam */
        SetTooltipOf(lParam, false);
        break;
    case 9: /* 0x53DD01: the extended tooltip of the text lParam */
        SetTooltipOf(lParam, true);
        break;
    case 10: { /* 0x53DD42: the wheel: a positive high word scrolls up, a negative one down */
        const int16_t hi = static_cast<int16_t>(static_cast<uint32_t>(wParam) >> 16);
        if (hi > 0)
            ScrollListUp();
        else if (hi < 0)
            ScrollListDown();
        break;
    }
    case 11: /* 0x53DDC6: the settler event 0x47 with the stored value */
        SendEvent(0x47, SentValue(), 0);
        break;
    default: /* 4..7 and the others do nothing */
        break;
    }
    return true;
}

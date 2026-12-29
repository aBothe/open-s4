/* game/GuiRefreshRandomMapValues.cpp - the value refresh of the random map parameters dialog after an arrow (see
   GuiRefreshRandomMapValues.hpp). Free functions in an anonymous namespace. The original's stack frame holds its text buffers at
   esp+0x20 (0x100 bytes); they are local arrays here. The original's exception frame has no cleanup of its own (the event is a plain
   CEvn_Event), so no unwinding is needed. */
#include "game/LobbyScreenState.hpp"
#include "s4.h"
#include "game/GuiRefreshRandomMapValues.hpp"
#include "game/GuiRefresh.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "CRandomMaps.hpp"
#include "game/states/campaigns/CStateMDRandomMapParameters.hpp"
#include "addons/CAddOn.hpp"
#include "addons/CMissionCD2.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "msvc6_crt.h"
#include "game/GuiRefreshRandomMapParameters.hpp"
#include "game/AddOnFlags.hpp"

using game::states::menus::CStateMainMenu;
using game::states::addons::CStateMDRandomMapParameters;

namespace {

/* the add-on flags (0xA15880, bit 0) and the byte after them (0xA15881): see GuiRefreshRandomMapParameters.cpp */
/* 0xA17290 (not named): the select flag of control 0x7D6; cleared by this refresh before the counts */
/* 0xA171D0 (not named): enables control 0x7D5; when set, the preview text of control 0x7BF is shown */
/* 0x7B7740 (not named): a narrow text of the screen (the control 0x7D3); a null pointer shows the empty text */
const char *&NarrowText7740() { return const_cast<const char *&>(::game::LobbyScreenState::Instance().editText.ptr); }

/* the text of a string id, as the text manager gives it (GetText, slot 1 of the original) */
const char *TextOf(int id) { return resources::CTextManager::Current()->GetText(id); }

/* SetText of a control on the current dialog (the dialog and the engine are read at the call, as the original does) */
void SetDialogText(int ctrl, const char *text)
{
    engine::IGuiEngine::Current()->SetText(CStateMainMenu::CurrentDialog(), ctrl, text);
}

/* the event of the original: CEvn_Event(type, wParam, 0) through the event engine's SendAMessage */
void SendEvent(unsigned type, unsigned wParam)
{
    engine::CEvn_Event ev(type, wParam, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* 0x547961-0x547A9C (only with the event engine): the add-on flags. Event 0x4B carries the flags byte when CAddOn or CMissionCD2 is
   available, else 0. Event 0x4C carries the byte 0xA15881 when CMissionCD2 is available, else 0. */
void SendAddOnEvents()
{
    const bool anyAddOn = addons::CAddOn::CallIsAvailable() || addons::CMissionCD2::CallIsAvailable();
    SendEvent(0x4B, anyAddOn ? ::AddOnFlags::Bits() : 0u);
    SendEvent(0x4C, addons::CMissionCD2::CallIsAvailable() ? ::GuiRefreshRandomMapParameters::Byte15881() : 0u);
}

/* 0x547C4B-0x547D9A: the text of the map size (control 0x7AC). Each size 0x100 .. 0x400 in steps of 0x40 has its text; any other size is
   set to 0x200 (the original stores it) and shows the text of 0x200. */
int MapSizeTextId()
{
    uint32_t &size = CStateMDRandomMapParameters::Block().mapSize;
    switch (size) {
    case 0x100: return 0xCCF;
    case 0x140: return 0xCD0;
    case 0x180: return 0xCD1;
    case 0x1C0: return 0xCD2;
    case 0x200: return 0xCD3;
    case 0x240: return 0xCD4;
    case 0x280: return 0xCD5;
    case 0x2C0: return 0xCD6;
    case 0x300: return 0xCD7;
    case 0x340: return 0xCD8;
    case 0x380: return 0xCD9;
    case 0x3C0: return 0xCDA;
    case 0x400: return 0xCCE;
    default:
        size = 0x200;
        return 0xCD3;
    }
}

} /* namespace */

/* 0x5478F0 (cdecl, no arguments; ret 0): see GuiRefreshRandomMapValues.hpp. The order of the stores, the events and the texts is the
   original's. */
void CC_CDECL S4R_RefreshRandomMapParameterValues(void)
{
    /* 0x547921: the images of control 0x7D6, then the select flags and the enable flag of 0x7D5 after the counts refresh */
    engine::IGuiEngine::Current()->SetImages(CStateMainMenu::CurrentDialog(), 0x7D6, 0x1F, 0x1F);
    ::GuiRefreshRandomMapParameters::Byte17290() = 0;
    S4R_RefreshRandomMapCounts();
    engine::IGuiEngine::Current()->EnableControl(CStateMainMenu::CurrentDialog(), 0x7D5, ::GuiRefreshRandomMapParameters::Byte171D0() != 0);

    /* 0x547955: the add-on events, only with the event engine */
    if (engine::IEventEngine::Current() != nullptr)
        SendAddOnEvents();

    /* 0x547AFF-0x547B54: the text of the minerals (control 0x7D0); 1 -> 0x808, 2 -> 0x801, 3 -> 0x7FE */
    switch (CStateMDRandomMapParameters::StartResources()) {
    case ::game::StartResourceLevel::Few: SetDialogText(0x7D0, TextOf(0x808)); break;
    case ::game::StartResourceLevel::Medium: SetDialogText(0x7D0, TextOf(0x801)); break;
    case ::game::StartResourceLevel::Many: SetDialogText(0x7D0, TextOf(0x7FE)); break;
    default: break;
    }

    /* 0x547B56-0x547BB4: the text of the cycle (control 0x7C3); the values 1 .. 5 */
    static const int kCycleTextIds[5] = {0x7F8, 0x7F9, 0x7FA, 0x905, 0x7FB};
    const int cycle = CStateMDRandomMapParameters::Cycle();
    if (cycle >= 1 && cycle <= 5)
        SetDialogText(0x7C3, TextOf(kCycleTextIds[cycle - 1]));

    /* 0x547BCD: the select flag of control 0x7D6 */
    engine::IGuiEngine::Current()->SelectControl(CStateMainMenu::CurrentDialog(), 0x7D6, ::GuiRefreshRandomMapParameters::Byte17290() != 0);

    /* 0x547BEC: the narrow text of the screen (control 0x7D3); the empty text when it is null */
    SetDialogText(0x7D3, NarrowText7740() != nullptr ? NarrowText7740() : MsvcString_Nullstr);

    /* 0x547C0F-0x547C49: the game name (the wide GameName, state of the screen) as narrow text on control 0x7C1 */
    {
        char buf[0x100];
        const wchar_t *wide = CStateMDRandomMapParameters::GameName().ptr != nullptr ? CStateMDRandomMapParameters::GameName().ptr : MsvcWString_Nullstr;
        crt_wcstombs(buf, wide, 0x100);
        SetDialogText(0x7C1, buf);
    }

    /* 0x547C4B-0x547D9A: the map size text (control 0x7AC) */
    SetDialogText(0x7AC, TextOf(MapSizeTextId()));

    /* 0x547DAF-0x547DFD: the text of unk14 (control 0x7B0): (value & 3) 0 -> 0xCCC, 1 -> 0xCCD, 2 -> 0xCCB, 3 -> 0xCCA */
    static const int kUnk14TextIds[4] = {0xCCC, 0xCCD, 0xCCB, 0xCCA};
    SetDialogText(0x7B0, TextOf(kUnk14TextIds[CStateMDRandomMapParameters::Block().unk14 & 3]));

    /* 0x547E16-0x547EC8: the land mass text (control 0x7B7): 10 .. 90 in steps of 10 have the texts 0xCC1 .. 0xCC9; any other value
       becomes 70 (0x46) and shows the text 0xCC5 */
    static const int kLandMassTextIds[9] = {0xCC1, 0xCC2, 0xCC3, 0xCC4, 0xCC5, 0xCC6, 0xCC7, 0xCC8, 0xCC9};
    {
        uint32_t &landMass = CStateMDRandomMapParameters::Block().landMass;
        const uint32_t offset = landMass - 10u;
        int textId;
        if (offset <= 0x50 && offset % 10 == 0) {
            textId = kLandMassTextIds[offset / 10];
        } else {
            landMass = 0x46;
            textId = 0xCC5;
        }
        SetDialogText(0x7B7, TextOf(textId));
    }

    /* 0x547EE0-0x547F1C: the random number as text (control 0x7B4, "%i"); the players are stored in unk20 (0x7B8880) */
    CStateMDRandomMapParameters::Block().unk20 = static_cast<uint32_t>(CStateMDRandomMapParameters::Players());
    {
        char numberBuf[0x100];
        crt_sprintf(numberBuf, "%i", static_cast<int>(CStateMDRandomMapParameters::Block().seed));
        SetDialogText(0x7B4, numberBuf);
    }

    /* 0x547F1E-0x547F5A: the text of the mineral resources (control 0x7BB): 5 -> 0x808, 0xA -> 0x801, 0xF -> 0x7FE; any other value becomes 0xA (text 0x801) */
    {
        ::game::MineralResourceLevel &level = CStateMDRandomMapParameters::Block().mineralResources;
        int textId;
        if (level == ::game::MineralResourceLevel::Low) {
            textId = 0x808;
        } else if (level == ::game::MineralResourceLevel::High) {
            textId = 0x7FE;
        } else {
            if (level != ::game::MineralResourceLevel::Medium)
                level = ::game::MineralResourceLevel::Medium;
            textId = 0x801;
        }
        SetDialogText(0x7BB, TextOf(textId));
    }

    /* 0x547F87-0x547FB3: when the flag 0xA171D0 is set, the random map encoder (CRandomMaps slot 7, static) writes the preview
       text of the block and the text is set on control 0x7BF */
    if (::GuiRefreshRandomMapParameters::Byte171D0() != 0) {
        char textBuf[0x100];
        static_cast<CRandomMaps *>(::game::states::menus::CStateEndStatistic::Obj65D6D0())->CallEncodeSettings(reinterpret_cast<const CRandomMaps::Settings *>(&CStateMDRandomMapParameters::Block()), textBuf);
        SetDialogText(0x7BF, textBuf);
    }
}

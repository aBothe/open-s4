/* game/GuiTooltips.cpp - the tooltip procedures (see GuiTooltips.hpp). The GUI engine is GuiEngine2 (IGuiEngine); the texts come from
   CTextManager. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/GuiTooltips.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/GuiRefreshDialogs.hpp"
#include "game/GuiRefreshDialogCImage.hpp"
#include "resources/CTextManager.hpp"

/* SetTooltip (0x5C1284) or SetTooltipExt (0x5C1280) with the text of the id: -1 gives the empty text. The original reads the text
   manager (0xA32A3C) and then the GUI engine (0xA32A0C); both are read here in the same order. */
void SetTooltipText(int32_t textId, bool ext)
{
    const char *text = engine::IGuiEngine::EmptyText();
    if (textId != -1) {
        text = resources::CTextManager::Current()->GetText(textId);
    }
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (ext) {
        gui->SetTooltipExt(text);
    } else {
        gui->SetTooltip(text);
    }
}

/* The body shared by the dialog procedures that only refresh and show tooltips (cdecl, three arguments; ret). False without the event
   engine (0xA32A10). Event 0 calls refresh; 1 plays the GUI sound (argument 2, bit 16); 8 and 9 show the tooltip and the extended
   tooltip of argument 3; every other event only returns true. */
bool RefreshingDialogProc(int32_t event, int32_t ctrl, int32_t param, void (*refresh)())
{
    if (engine::IEventEngine::Current() == nullptr)
        return false;
    switch (event) {
    case 0:
        refresh();
        break;
    case 1:
        S4R_GuiSound(((static_cast<uint32_t>(ctrl) >> 16) & 1u) != 0 ? 1 : 0);
        break;
    case 8:
        SetTooltipText(param, false);
        break;
    case 9:
        SetTooltipText(param, true);
        break;
    default:
        break;
    }
    return true;
}

/* 0x554560 (event 0 calls 0x5544F0, which is not rebuilt) */
bool CC_CDECL S4R_DialogProc_554560(int32_t event, int32_t ctrl, int32_t param)
{
    return RefreshingDialogProc(event, ctrl, param, [] { reinterpret_cast<void (CC_CDECL *)()>(EXE_ADDRESS(0x005544F0u))(); });
}

/* 0x554720 (event 0 refreshes dialog 0x23) */
bool CC_CDECL S4R_DialogProc_554720(int32_t event, int32_t ctrl, int32_t param)
{
    return RefreshingDialogProc(event, ctrl, param, [] { S4R_RefreshDialog23Texts(); });
}

/* 0x540B80: the same shape, but the sound of event 1 reads bit 16 of argument 3, not of argument 2 (0x540C24). Event 0 calls 0x540B10,
   which is not rebuilt. */
bool CC_CDECL S4R_DialogProc_540B80(int32_t event, int32_t ctrl, int32_t param)
{
    return RefreshingDialogProc(event, event == 1 ? param : ctrl, param,
                                [] { S4R_RefreshDialogCImage(); });
}

/* 0x55F170 (event 0 resets the labels of dialog 1) */
bool CC_CDECL S4R_DialogProc_55F170(int32_t event, int32_t ctrl, int32_t param)
{
    return RefreshingDialogProc(event, ctrl, param, [] { S4R_RefreshDialog1Zeros(); });
}

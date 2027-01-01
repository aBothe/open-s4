/**
 * @file CStateGame_InfoDialog.cpp
 * @brief the in-game info dialog's message procedure (0x53EF70, cdecl: the message, wParam, lParam; cases 0 texts, 1 GUI sound, 3 the event 0x72 for the label 0x9CE, 8 and 9 the tooltips) and its texts (0x53EF00). Hooked in dllmain (0x53EF70, the dialog 0x14 procedure); the random map parameters' network error box (CStateMDRandomMapParameters_Event.cpp) passes it to OpenDialog directly. Its references: 0x4BD237 is in the message-sequence function 0x4BABC0 (called by CLogic::Update at tick 1 and every 840 ticks with the queue 0x79F3C8): when a queued message is due, the function stores its text into the bottom-line string (0xA15894), closes dialog 0xA and opens dialog 0x14 with this procedure. The other references (0x4BD4A0, 0x4C153E, 0x4D294A, 0x4D5348 and so on) are in the other menu and state functions. No run called the procedure (the hunt map for 75 s, the fast starts, the menu path to Romans 1), so no queued message was due in those runs; the queue's contents and conditions are not yet known. The function 0x4BABC0 runs eight per-player checks (0x4BAD30â€“0x4BAF60, one per player of 0x7D207C, on the statistics object 0x795938) and posts the event 0x277; the dialog text comes from the advisor's statistics conditions (a gameplay condition such as a shortage), which the test maps did not meet. Checked: `checkrets.py` 0 mismatches of 869 hooks (with the code built, not hooked).
 * @details
 */

/*
 * game/states/CStateGame_InfoDialog.cpp - the in-game info dialog's message procedure (0x53EF70, cdecl, three arguments:
 * the message, wParam, lParam; the GUI engine calls it) and its text helper (0x53EF00): the texts of the dialog's two
 * labels (0x9CE, 0x9CF) and the bottom line (0x9D7), the tooltips, the GUI sound, and the event 0x72 to the event engine.
 */
#include "game/SErrorDialogText.hpp"
#include "msvc6.h"
#include "game/states/CStateGame_InfoDialog.hpp"
#include "resources/GuiSound.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "resources/CTextManager.hpp"
#include "engine/GuiDialog.hpp"

using resources::CTextManager;

/* the dialog's id and controls (the texts of the messages) */
#define INFO_DIALOG         engine::GuiDialog::Dialog14
#define INFO_TEXT_LABEL     0x9CE            /* label whose click sends the event 0x72 */
#define INFO_TEXT_SECOND    0x9CF
#define INFO_TEXT_BOTTOM    0x9D7
#define TEXT_ID_FIRST       0x90D
#define TEXT_ID_SECOND      0x94E
#define EVENT_INFO_CLICK    0x72
#define CONTROL_MASK        0xFFFF
#define WPARAM_SOUND        0x10000          /* wParam flag: the sound 1 (not 0) */

/* the bottom line's text pointer at 0xA15894 (NULL when none is set) */
const char *BottomLineText()
{
    return game::SErrorDialogText::Text()->ptr;
}

/* 0x53EF00 (no arguments): the texts of the info dialog: the two texts of the text table, and the bottom line (the
   string at 0xA15894, or the empty string of the C library when that is not set) */
void S4R_InGameInfoDialog_UpdateTexts()
{
    CTextManager *texts = resources::CTextManager::Current();
    if (!texts)
        return;
    engine::IGuiEngine::Current()->SetText(INFO_DIALOG, INFO_TEXT_LABEL, texts->GetText(TEXT_ID_FIRST));
    engine::IGuiEngine::Current()->SetText(INFO_DIALOG, INFO_TEXT_SECOND, texts->GetText(TEXT_ID_SECOND));
    const char *bottom = BottomLineText();
    if (!bottom)
        bottom = msvc6::MsvcString::Nullstr();   /* the C library's empty string (its import slot) */
    engine::IGuiEngine::Current()->SetText(INFO_DIALOG, INFO_TEXT_BOTTOM, bottom);
}

/* 0x53EF70 (cdecl, three arguments: msg, wParam, lParam). Without an event engine it returns false. Otherwise:
   0: the texts; 1: the GUI sound (1 when the wParam flag is set, else 0); 3: when the control of wParam is the label,
   the event 0x72 to the event engine; 8: the tooltip (the text of lParam, or the empty tooltip when lParam is -1);
   9: the extended tooltip (the same). All other messages are handled with true. */
bool CC_CDECL S4R_InGameInfoDialog(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case 0:
        S4R_InGameInfoDialog_UpdateTexts();
        return true;
    case 1:
        S4R_GuiSound((wParam & WPARAM_SOUND) ? 1 : 0);
        return true;
    case 3:
        if ((wParam & CONTROL_MASK) == INFO_TEXT_LABEL) {
            engine::CEvn_Event ev(EVENT_INFO_CLICK, 0, 0);
            engine::IEventEngine::Current()->SendAMessage(ev);
        }
        return true;
    case 8:
        if (lParam == -1)
            engine::IGuiEngine::Current()->SetTooltip(engine::IGuiEngine::EmptyText());   /* the empty tooltip string itself */
        else
            engine::IGuiEngine::Current()->SetTooltip(resources::CTextManager::Current()->GetText(lParam));
        return true;
    case 9:
        if (lParam == -1)
            engine::IGuiEngine::Current()->SetTooltipExt(engine::IGuiEngine::EmptyText());   /* the empty tooltip string itself */
        else
            engine::IGuiEngine::Current()->SetTooltipExt(resources::CTextManager::Current()->GetText(lParam));
        return true;
    default:
        return true;
    }
}

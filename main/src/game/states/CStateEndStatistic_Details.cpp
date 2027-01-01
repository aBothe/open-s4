/*
 * CStateEndStatistic_Details.cpp - the two functions that fill the details dialog (0x15) of the end statistic:
 * SetDetailHeaders 0x535BF0 (the three header texts) and SetDetailRows 0x535B00 (the ten detail rows: a font and two texts
 * each). Both are cdecl without arguments and plain ret; no caller reads eax (the callers 0x538AAD, 0x538C38, 0x538CA4,
 * 0x538B3A and 0x535C89 overwrite eax after the call).
 * The rows come from the table StatDetailEntry::Table() (0xA0AD78), from the scroll position CStateEndStatistic::DetailScroll()
 * on. The scroll position is written by the dialog procedure 0x538AF0 (CStateEndStatistic::DetailsDialogProc, _DetailsDialogProc.cpp).
 */
#include "msvc6.h"
#include "msvc6_string.h"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "game/states/CStateEndStatistic.hpp"
#include "game/states/StatDetailEntry.hpp"
#include "engine/GuiDialog.hpp"

using ::game::states::menus::CStateEndStatistic;
using ::game::states::menus::StatDetailEntry;

namespace game::states::menus {

namespace {

#define ESD_DIALOG engine::GuiDialog::Dialog15 /* the details dialog */
#define ESD_ROWS   10   /* rows (and control pairs) of the dialog */

/* the text of an entry's string: its buffer pointer, or the empty text when the string has no buffer (the original's test) */
const char *TextOf(const msvc6::MsvcString &text) { return text.CStr(); }

} /* namespace */

/* 0x535BF0 (cdecl, no arguments; ret): when the text manager exists, the header labels of dialog 0x15 get the texts 0x92B,
 * 0x92D and 0x92F of the table: control 0x83B gets 0x92B, control 0x83D gets 0x92D, control 0x83C gets 0x92F. */
void CC_CDECL CStateEndStatistic::SetDetailHeaders()
{
    resources::CTextManager *const texts = resources::CTextManager::Current();
    if (texts == nullptr) {
        return;
    }
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    gui->SetText(ESD_DIALOG, 0x83B, texts->GetText(0x92B));
    gui->SetText(ESD_DIALOG, 0x83D, texts->GetText(0x92D));
    gui->SetText(ESD_DIALOG, 0x83C, texts->GetText(0x92F));
}

/* 0x535B00 (cdecl, no arguments; ret): the ten rows from the scroll position [0xA0BB88] on. For the entry at index i (absolute)
 * with slot = i - base: control DetailControlsA()[slot] gets the entry's font and its first text, control DetailControlsB()[slot]
 * gets its second text. Both texts fall back to the empty text. The else branch (slot >= 10) is unreachable while the
 * scroll position does not change during the calls (the loop's bound reads the same value); it is kept as in the original. */
void CC_CDECL CStateEndStatistic::SetDetailRows()
{
    int32_t base = DetailScroll();
    int32_t index = base;
    if (index >= base + ESD_ROWS) {
        return;
    }
    do {
        const int32_t slot = index - base;
        const StatDetailEntry &entry = StatDetailEntry::Table()[index];
        const int32_t ctrlA = DetailControlsA()[slot];
        const int32_t ctrlB = DetailControlsB()[slot];
        engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
        gui->SetFontTemplate(ESD_DIALOG, ctrlA, entry.font);
        if (slot < ESD_ROWS) {
            gui->SetText(ESD_DIALOG, ctrlA, TextOf(entry.first));
            gui->SetText(ESD_DIALOG, ctrlB, TextOf(entry.second));
        } else {
            gui->SetText(ESD_DIALOG, ctrlA, engine::IGuiEngine::EmptyText());
            gui->SetText(ESD_DIALOG, ctrlB, engine::IGuiEngine::EmptyText());
        }
        ++index;
        base = DetailScroll();
    } while (index < base + ESD_ROWS);
}

} /* namespace game::states::menus */

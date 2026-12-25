/* CGuiEventHandler_InfoPanel.cpp - the message procedure of the info panel dialog 0x1A (0x55D9F0; cdecl: msg, wParam, lParam;
 * returns false only without the event engine (0xA32A10), otherwise true). CGuiEventHandler::ReplacePanel's table opens it for
 * the panel type 34 (CGuiEventHandler_Panels.cpp).
 *
 * Messages (GuiEngine2): 0 open: CInfoPanel::RefreshImages (0x55D990). 1 hover: the GUI sound 1 when bit 16 of wParam is set,
 * else 0. 2: CInfoPanel::RefreshSliders (0x55D700). 3 click on the control id (wParam low word):
 *   0x308..0x30E: the event CEvn_Logic 0x1B2 with wParam 0xA, 0x14, 0x10, 0x24, 9, 0x18 and 0xB (lParam 0), after the selected
 *                 row 0x7943D8 is set to -1; then the GUI sound 2.
 *   0x30F..0x31A: nothing.
 *   0x31B..0x31F: RefreshSliders, the slider values 0xA1823C[i] go to the entries 0x7943AC + 8i (i < count at 0x7943A0), the
 *                 event CEvn_Logic 0x1BD (no wParam, no lParam), then the slider refresh of dialog 0x1A (0x55D780).
 *   0xB40:        the selected row is -1, the event CEvn_Logic 0x1B2 with wParam 0x16, then the GUI sound 2.
 *   others:       nothing.
 * 8 and 9 the tooltips (the text of lParam, the empty text for -1). All other messages return true.
 */
#include "s4.h"
#include "game/info/CInfoPanel.hpp"
#include "game/GuiRefreshDialog1A.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"

namespace {

/* the dialog's message numbers beyond GuiEngine.hpp's GUI_EVENT_* (the open, hover and tooltip ones are there) */
constexpr int kEventRefreshSliders = 2;
constexpr int kEventClick = 3;

/* the click sound */
constexpr int kSoundClick = 2;

/* the control ids of the click */
constexpr uint32_t kRowFirst = 0x308;  /* the row events 0x308..0x30E */
constexpr uint32_t kRowLast = 0x30E;
constexpr uint32_t kSliderFirst = 0x31B; /* the slider block 0x31B..0x31F */
constexpr uint32_t kSliderLast = 0x31F;
constexpr uint32_t kControlWide = 0xB40;

/* the events */
constexpr unsigned kEventRow = 0x1B2;     /* CEvn_Logic of the rows and of 0xB40 */
constexpr unsigned kEventSlider = 0x1BD;  /* CEvn_Logic after the slider block */

/* the wParam of each row event 0x308..0x30E (index = id - 0x308) */
constexpr unsigned kRowWParam[kRowLast - kRowFirst + 1] = {0x0A, 0x14, 0x10, 0x24, 0x09, 0x18, 0x0B};
/* the rows below this index (0x308..0x30A) are built with the imported constructor, the others with the inline one */
constexpr uint32_t kRowsImported = 3;
/* the wParam of the event of control 0xB40 */
constexpr unsigned kWideWParam = 0x16;

/* the count of the entries (0x7943A0) */
int32_t EntryCount() { return GAME_VAR(int32_t, 0x007943A0); }

/* the selected row (0x7943D8, the name is a guess): it is set to -1 before the row events */
int32_t &SelectedRow() { return GAME_VAR(int32_t, 0x007943D8); }

/* the entries' second dwords (0x7943AC + 8i) and the slider values kept per entry (0xA1823C[i]) */
int32_t &EntryValue(int32_t i) { return GAME_VAR(int32_t, 0x007943AC + 8u * static_cast<uint32_t>(i)); }
int32_t &SliderValue(int32_t i) { return GAME_VAR(int32_t, 0x00A1823C + 4u * static_cast<uint32_t>(i)); }

/* the sound of a word: 1 when bit 16 is set, else 0 */
int SoundOfWord(unsigned word)
{
    return (word & 0x10000) ? 1 : 0;
}

/* a CEvn_Logic of the type with the wParam and lParam 0 (player 0), sent to the event engine */
void SendLogic(unsigned type, unsigned wParam)
{
    engine::CEvn_Logic ev(type, wParam, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the row events: the selected row is cleared first */
void SendRowEvent(unsigned wParam)
{
    SelectedRow() = -1;
    SendLogic(kEventRow, wParam);
}

/* the row events 0x308..0x30A and 0xB40 are built with the imported CEvn_Event constructor (EventEngine.dll, 0x5C10B0) and
 * the vtable is switched after it, as the original does; its extra word is not the one of the inline constructor */
void SendRowEventImported(unsigned wParam)
{
    SelectedRow() = -1;
    engine::CEvn_Logic ev(kEventRow, wParam, 0);
    engine::CEvn_Logic::FromImport(&ev, kEventRow, wParam, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the slider block: the kept values of the sliders go to the entries, then the event and the slider refresh */
void OnSliderBlock()
{
    S4R_CInfoPanel_RefreshSliders();
    const int32_t count = EntryCount();
    for (int32_t i = 0; i < count; ++i)
        EntryValue(i) = SliderValue(i);
    SendLogic(kEventSlider, 0);
    S4R_RefreshDialog1ASliders();
}

/* a click on control id (the low word of wParam) */
void OnClick(uint32_t id)
{
    if (id >= kRowFirst && id <= kRowLast) {
        const uint32_t index = id - kRowFirst;
        if (index < kRowsImported)
            SendRowEventImported(kRowWParam[index]);
        else
            SendRowEvent(kRowWParam[index]);
        S4R_GuiSound(kSoundClick);
    } else if (id >= kSliderFirst && id <= kSliderLast) {
        OnSliderBlock();
    } else if (id == kControlWide) {
        SendRowEventImported(kWideWParam);
        S4R_GuiSound(kSoundClick);
    }
}

/* the tooltip of the text id lParam (-1: the empty text), plain or ext */
void SetTooltipOf(int lParam, bool extended)
{
    const char *text = (lParam == -1)
        ? engine::IGuiEngine::EmptyText()
        : resources::CTextManager::Current()->GetText(lParam);
    if (extended)
        engine::IGuiEngine::Current()->SetTooltipExt(text);
    else
        engine::IGuiEngine::Current()->SetTooltip(text);
}

} // namespace

/* 0x55D9F0 (cdecl; the info panel dialog 0x1A). See the file comment. */
bool CC_CDECL S4R_Dialog1A_MessageProc(int msg, int wParam, int lParam)
{
    if (!engine::IEventEngine::Current())
        return false;
    switch (msg) {
    case GUI_EVENT_OPEN:
        S4R_CInfoPanel_RefreshImages();
        return true;
    case GUI_EVENT_HOVER:
        S4R_GuiSound(SoundOfWord(static_cast<unsigned>(wParam)));
        return true;
    case kEventRefreshSliders:
        S4R_CInfoPanel_RefreshSliders();
        return true;
    case kEventClick:
        OnClick(static_cast<uint32_t>(wParam) & 0xFFFF);
        return true;
    case GUI_EVENT_TOOLTIP:
        SetTooltipOf(lParam, false);
        return true;
    case GUI_EVENT_TOOLTIP_EXT:
        SetTooltipOf(lParam, true);
        return true;
    default:
        return true;
    }
}

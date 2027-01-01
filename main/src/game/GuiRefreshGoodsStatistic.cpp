/* game/GuiRefreshGoodsStatistic.cpp - GUI refresh of the goods statistic texts on dialog 1 (see GuiRefreshGoodsStatistic.hpp).
   The values are the dwords that CGoodsStatisticInfo writes (0x794618..0x794640); their names are guesses from that writer. */
#include "game/info/CExtendedMenuInfo.hpp"
#include "msvc6.h"
#include "game/GuiRefreshGoodsStatistic.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "Win32Imports.h"
#include "engine/GuiDialog.hpp"
#include "util/BoundedText.hpp"

namespace {

/* the dialog of the texts */
constexpr engine::GuiDialog kGoodsDialog = engine::GuiDialog::Dialog01;

/* 0x660A48 = "%u%%" (read-only data): the value and a percent sign */
const char *UnsignedPercentFormat() { return "%u%%"; }

/* one text: its control, the value dword and whether the format has the percent sign */
struct GoodsText {
    int32_t ctrl;
    const uint32_t *value;
    bool percent;
};

/* the texts in the order of the original (each one is an independent SetText) */
const GoodsText kGoodsTexts[] = {
    {0x26E, &::game::info::CExtendedMenuInfo::Instance().stat10, false}, {0x26F, &::game::info::CExtendedMenuInfo::Instance().stat14, false}, {0x270, &::game::info::CExtendedMenuInfo::Instance().stat1C, false}, {0x271, &::game::info::CExtendedMenuInfo::Instance().stat18, false},
    {0x276, &::game::info::CExtendedMenuInfo::Instance().stat20, false}, {0x277, &::game::info::CExtendedMenuInfo::Instance().stat08, false}, {0x278, &::game::info::CExtendedMenuInfo::Instance().stat0C, false}, {0x279, &::game::info::CExtendedMenuInfo::Instance().stat24, false},
    {0x27D, &::game::info::CExtendedMenuInfo::Instance().stat28, true},  {0x27E, &::game::info::CExtendedMenuInfo::Instance().stat2C, true},  {0x27F, &::game::info::CExtendedMenuInfo::Instance().stat30, false},
};

} /* namespace */

/* 0x55EF80 (cdecl, no arguments; ret 0): no check of the GUI engine, as the original. A 0x34-byte buffer takes each text (the original's
   frame size). */
void CC_CDECL S4R_RefreshGoodsStatisticTexts(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    char text[0x34];
    for (const GoodsText &entry : kGoodsTexts) {
        const int32_t value = static_cast<int32_t>(*entry.value);
        if (entry.percent)
            util::FormatText(text, UnsignedPercentFormat(), value);
        else
            util::FormatText(text, game::GuiStrings::PercentU(), value);
        gui->SetText(kGoodsDialog, entry.ctrl, text);
    }
}

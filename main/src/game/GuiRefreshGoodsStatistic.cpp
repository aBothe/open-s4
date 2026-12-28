/* game/GuiRefreshGoodsStatistic.cpp - GUI refresh of the goods statistic texts on dialog 1 (see GuiRefreshGoodsStatistic.hpp).
   The values are the dwords that CGoodsStatisticInfo writes (0x794618..0x794640); their names are guesses from that writer. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/GuiRefreshGoodsStatistic.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "Win32Imports.h"

namespace {

/* the dialog of the texts */
constexpr int32_t kGoodsDialog = 1;

/* 0x660A48 = "%u%%" (read-only data): the value and a percent sign */
const char *UnsignedPercentFormat() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00660A48)); }

/* the dword at an address of the goods statistic values (the addresses of kGoodsTexts) */
int32_t &Int32At(uintptr_t address)
{
    return GAME_VAR(int32_t, address);
}

/* one text: its control, the address of the value dword and whether the format has the percent sign */
struct GoodsText {
    int32_t ctrl;
    uintptr_t valueAddress;
    bool percent;
};

/* the texts in the order of the original (each one is an independent SetText) */
const GoodsText kGoodsTexts[] = {
    {0x26E, EXE_ADDRESS(0x00794620), false}, {0x26F, EXE_ADDRESS(0x00794624), false}, {0x270, EXE_ADDRESS(0x0079462C), false}, {0x271, EXE_ADDRESS(0x00794628), false},
    {0x276, EXE_ADDRESS(0x00794630), false}, {0x277, EXE_ADDRESS(0x00794618), false}, {0x278, EXE_ADDRESS(0x0079461C), false}, {0x279, EXE_ADDRESS(0x00794634), false},
    {0x27D, EXE_ADDRESS(0x00794638), true},  {0x27E, EXE_ADDRESS(0x0079463C), true},  {0x27F, EXE_ADDRESS(0x00794640), false},
};

} /* namespace */

/* 0x55EF80 (cdecl, no arguments; ret 0): no check of the GUI engine, as the original. A 0x34-byte buffer takes each text (the original's
   frame size). */
void CC_CDECL S4R_RefreshGoodsStatisticTexts(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    char text[0x34];
    for (const GoodsText &entry : kGoodsTexts) {
        const int32_t value = Int32At(entry.valueAddress);
        if (entry.percent)
            winapi::user32::wsprintfA(text, UnsignedPercentFormat(), value);
        else
            winapi::user32::wsprintfA(text, game::GuiStrings::PercentU(), value);
        gui->SetText(kGoodsDialog, entry.ctrl, text);
    }
}

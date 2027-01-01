/* game/GuiRefreshTradeStats.cpp - GUI refresh of the trade statistic panel (0x52A450, dialog 0x11; see GuiRefreshTradeStats.hpp).
   The statistic block at 0x794660 is written by CTradingBuildingRole (its names are used here; CEyeCatcherRole names the same bytes).
   The image of the statistic, the text of the type and the image of a trade kind come from game::GuiKindImages. The table of the control
   pairs (0x5FA8B4) and of the kind records (0x5FA564) are read at their addresses. The dialog's name is not known: the controls are the
   ids of the original's calls. */
#include "game/MaterialTooltip.hpp"
#include "game/info/CPortInfo.hpp"
#include "msvc6.h"
#include "game/GuiRefreshTradeStats.hpp"
#include "game/GuiKindImages.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "Win32Imports.h"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"
#include "util/BoundedText.hpp"

using game::roles::buildings::CTradingBuildingRole;
using game::GuiButton;

namespace {

/* the dialog of the panel (0x11) and its controls (the ids of the original's calls) */
constexpr engine::GuiDialog kDialog = engine::GuiDialog::Dialog11;
constexpr int32_t kTypeTextCtrl = 0x404;
constexpr int32_t kCount1TextCtrl = 0x405;
constexpr int32_t kCount0TextCtrl = 0x406;
constexpr int32_t kImageCtrl = 0x409;
constexpr int32_t kByteACtrl = 0x40A;

/* the trade kinds are 1..0x2A; the original shows nothing for kind 0 and for the kinds 0x2B and more */
constexpr int32_t kTradeKindLimit = 0x2B;
/* the mode values of CGameSettings::m_gameMode (+0x290) that hide control 0x421 (1 and 3; the original tests them in this order) */
constexpr int32_t kModeHidesCtrl = 1;
constexpr int32_t kModeHidesCtrlAlt = 3;
/* the type byte (0x794668) that selects the enable state of the byte A (0x20) */
constexpr uint8_t kTypeSelectsByteA = 0x20;

/* the trade pairs: 15 pairs of signed bytes (kind, value) at 0x794674; the loop of the original reads them one by one */
constexpr int32_t kTradePairCount = 15;

/* one entry of the control pair table (ControlPairs, eight bytes): the text control and the image control of a pair */
struct ControlPair {
    int32_t textCtrl;
    int32_t imageCtrl;
};
static_assert(sizeof(ControlPair) == 8, "ControlPair");
static_assert(offsetof(ControlPair, imageCtrl) == 4, "imageCtrl");

/* the busy byte of the panel refresh (0xA094E4): 1 while the refresh runs, 0 when it is done */

const ::game::info::SlotValuePair *TradePairs() { return ::game::info::CPortInfo::Instance().pairs; }
const ControlPair *ControlPairs()
{
    /* 0x5FA8B4 of the original */
    static constexpr ControlPair pairs[kTradePairCount] = {
        {1055, 1044}, {1056, 1045}, {1058, 1059}, {1062, 1064}, {1063, 1065},
        {1046, 1035}, {1047, 1036}, {1032, 1031}, {1048, 1037}, {1049, 1038},
        {1050, 1039}, {1051, 1040}, {1052, 1041}, {1053, 1042}, {1054, 1043},
    };
    return pairs;
}

/* 0x62CC14 = "%u" (read-only data) and 0x660A44 = "+%u" */
const char *PlusUnsignedFormat() { return "+%u"; }

} /* namespace */

/* 0x52A450 (cdecl, no arguments; ret 0): see GuiRefreshTradeStats.hpp. The GUI object is read once; nothing in between changes it.
   The image of the statistic is pushed with a zero image2 argument of SetImages, as the original leaves it on the stack. */
void CC_CDECL S4R_RefreshTradeStatPanel(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;

    /* the race and the type are read as signed bytes (movsx in the original); the type byte itself is compared below */
    const int32_t race = static_cast<int8_t>(CTradingBuildingRole::StatRace());
    const int32_t type = static_cast<int8_t>(CTradingBuildingRole::StatTypeLow());

    ::GuiRefreshTradeStats::TradeStatsBusyFlag() = 1;
    gui->SetImages(kDialog, kImageCtrl, game::GuiKindImages::StatisticImage(race, type, 0), 0);
    gui->SetText(kDialog, kTypeTextCtrl, game::GuiKindImages::TypeText(race, type));

    char buf[0x100];

    /* count 1: a signed byte shown as "%u" (a negative value shows as its unsigned 32-bit form, as the original) */
    const int32_t statValue = static_cast<int8_t>(CTradingBuildingRole::StatCount1());
    util::FormatText(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(statValue));
    gui->SetText(kDialog, kCount1TextCtrl, buf);

    /* count 0: "+%u" and visible above 0; hidden otherwise (no text change) */
    const int32_t statIncrease = static_cast<int8_t>(CTradingBuildingRole::StatCount0());
    if (statIncrease > 0) {
        util::FormatText(buf, PlusUnsignedFormat(), static_cast<uint32_t>(statIncrease));
        gui->SetText(kDialog, kCount0TextCtrl, buf);
    }
    gui->SetControlVisibility(kDialog, kCount0TextCtrl, statIncrease > 0);

    /* the selection of 0x403 is the working flag being zero; its visibility is the byte B, the control 0x40A the byte A */
    gui->SelectControl(kDialog, static_cast<int32_t>(GuiButton::TradeStopProduction), CTradingBuildingRole::StatWorking() == 0);
    gui->SetControlVisibility(kDialog, static_cast<int32_t>(GuiButton::TradeStopProduction), CTradingBuildingRole::StatByteB() != 0);
    gui->SetControlVisibility(kDialog, kByteACtrl, CTradingBuildingRole::StatByteA() != 0);

    /* the 15 trade pairs: a kind 1..0x2A with a value above 0 fills its control pair (text, image, tooltip, both shown); any other
       pair hides both controls of its pair. The bytes are read again in every pass, as the original does. */
    for (int32_t i = 0; i < kTradePairCount; ++i) {
        const int32_t kind = static_cast<int8_t>(TradePairs()[i].slot15);
        const int32_t value = static_cast<int8_t>(TradePairs()[i].slot10);
        const ControlPair &pair = ControlPairs()[i];

        if (kind > 0 && kind < kTradeKindLimit && value > 0) {
            const int32_t magnitude = value < 0 ? -value : value; /* the original's (v ^ s) - s */
            util::FormatText(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(magnitude));
            gui->SetText(kDialog, pair.textCtrl, buf);

            gui->SetImages(kDialog, pair.imageCtrl, game::GuiKindImages::MaterialImage(kind), 0);

            const game::MaterialTooltip &tip = game::MaterialTooltip::Of(kind);
            gui->SetTooltipID(kDialog, pair.imageCtrl, tip.text, tip.text2);

            gui->SetControlVisibility(kDialog, pair.textCtrl, true);
            gui->SetControlVisibility(kDialog, pair.imageCtrl, true);
        } else {
            gui->SetControlVisibility(kDialog, pair.textCtrl, false);
            gui->SetControlVisibility(kDialog, pair.imageCtrl, false);
        }
    }

    /* the game mode (CGameSettings::m_gameMode, +0x290; read without a null check, as the original): 1 and 3 hide control 0x421 and
       leave; otherwise both 0x421 and 0x424 are enabled, by the byte A when the type is 0x20 and as enabled otherwise */
    const int32_t mode = game::CGameSettings::Current()->m_gameMode;
    if (mode == kModeHidesCtrl || mode == kModeHidesCtrlAlt) {
        gui->SetControlVisibility(kDialog, static_cast<int32_t>(GuiButton::TradeCargoSidebarMenu), false);
    } else if (CTradingBuildingRole::StatTypeLow() == kTypeSelectsByteA) {
        gui->EnableControl(kDialog, static_cast<int32_t>(GuiButton::TradeGoodsSidebarMenu), CTradingBuildingRole::StatByteA() != 0);
        gui->EnableControl(kDialog, static_cast<int32_t>(GuiButton::TradeCargoSidebarMenu), CTradingBuildingRole::StatByteA() != 0);
    } else {
        gui->EnableControl(kDialog, static_cast<int32_t>(GuiButton::TradeGoodsSidebarMenu), true);
        gui->EnableControl(kDialog, static_cast<int32_t>(GuiButton::TradeCargoSidebarMenu), true);
    }

    ::GuiRefreshTradeStats::TradeStatsBusyFlag() = 0;
}

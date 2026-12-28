/* game/GuiRefreshTradeStats.cpp - GUI refresh of the trade statistic panel (0x52A450, dialog 0x11; see GuiRefreshTradeStats.hpp).
   The statistic block at 0x794660 is written by CTradingBuildingRole (its names are used here; CEyeCatcherRole names the same bytes).
   The image of the statistic, the text of the type and the image of a trade kind come from game::GuiKindImages. The table of the control
   pairs (0x5FA8B4) and of the kind records (0x5FA564) are read at their addresses. The dialog's name is not known: the controls are the
   ids of the original's calls. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/GuiRefreshTradeStats.hpp"
#include "game/GuiKindImages.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CGameSettings.hpp"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "Win32Imports.h"

using game::roles::buildings::CTradingBuildingRole;

namespace {

/* the dialog of the panel (0x11) and its controls (the ids of the original's calls) */
constexpr int32_t kDialog = 0x11;
constexpr int32_t kTypeTextCtrl = 0x404;
constexpr int32_t kCount1TextCtrl = 0x405;
constexpr int32_t kCount0TextCtrl = 0x406;
constexpr int32_t kImageCtrl = 0x409;
constexpr int32_t kSelectCtrl = 0x403;
constexpr int32_t kByteACtrl = 0x40A;
constexpr int32_t kEnableCtrlA = 0x421;
constexpr int32_t kEnableCtrlB = 0x424;

/* the trade kinds are 1..0x2A; the original shows nothing for kind 0 and for the kinds 0x2B and more */
constexpr int32_t kTradeKindLimit = 0x2B;
/* the mode values of CGameSettings::m_gameMode (+0x290) that hide control 0x421 (1 and 3; the original tests them in this order) */
constexpr int32_t kModeHidesCtrl = 1;
constexpr int32_t kModeHidesCtrlAlt = 3;
/* the type byte (0x794668) that selects the enable state of the byte A (0x20) */
constexpr uint8_t kTypeSelectsByteA = 0x20;

/* the trade pairs: 15 pairs of signed bytes (kind, value) at 0x794674; the loop of the original reads them one by one */
constexpr int32_t kTradePairCount = 15;

/* one entry of the control pair table (0x5FA8B4, eight bytes): the text control and the image control of a pair */
struct ControlPair {
    int32_t textCtrl;
    int32_t imageCtrl;
};
static_assert(sizeof(ControlPair) == 8, "ControlPair");
static_assert(offsetof(ControlPair, imageCtrl) == 4, "imageCtrl");

/* one record of the trade kind table (0x5FA564, twenty bytes per kind): the tooltip text ids of the image control */
struct KindRecord {
    int32_t tooltipText;
    int32_t tooltipText2;
    int32_t spare[3];
};
static_assert(sizeof(KindRecord) == 20, "KindRecord");
static_assert(offsetof(KindRecord, tooltipText2) == 4, "tooltipText2");

/* the busy byte of the panel refresh (0xA094E4): 1 while the refresh runs, 0 when it is done */

const int8_t *TradePairs() { return reinterpret_cast<const int8_t *>(EXE_ADDRESS(0x00794674u)); }
const ControlPair *ControlPairs() { return reinterpret_cast<const ControlPair *>(EXE_ADDRESS(0x005FA8B4u)); }
const KindRecord *KindRecords() { return reinterpret_cast<const KindRecord *>(EXE_ADDRESS(0x005FA564u)); }

/* 0x62CC14 = "%u" (read-only data) and 0x660A44 = "+%u" */
const char *PlusUnsignedFormat() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00660A44u)); }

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
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(statValue));
    gui->SetText(kDialog, kCount1TextCtrl, buf);

    /* count 0: "+%u" and visible above 0; hidden otherwise (no text change) */
    const int32_t statIncrease = static_cast<int8_t>(CTradingBuildingRole::StatCount0());
    if (statIncrease > 0) {
        winapi::user32::wsprintfA(buf, PlusUnsignedFormat(), static_cast<uint32_t>(statIncrease));
        gui->SetText(kDialog, kCount0TextCtrl, buf);
    }
    gui->SetControlVisibility(kDialog, kCount0TextCtrl, statIncrease > 0);

    /* the selection of 0x403 is the working flag being zero; its visibility is the byte B, the control 0x40A the byte A */
    gui->SelectControl(kDialog, kSelectCtrl, CTradingBuildingRole::StatWorking() == 0);
    gui->SetControlVisibility(kDialog, kSelectCtrl, CTradingBuildingRole::StatByteB() != 0);
    gui->SetControlVisibility(kDialog, kByteACtrl, CTradingBuildingRole::StatByteA() != 0);

    /* the 15 trade pairs: a kind 1..0x2A with a value above 0 fills its control pair (text, image, tooltip, both shown); any other
       pair hides both controls of its pair. The bytes are read again in every pass, as the original does. */
    for (int32_t i = 0; i < kTradePairCount; ++i) {
        const int32_t kind = TradePairs()[2 * i];
        const int32_t value = TradePairs()[2 * i + 1];
        const ControlPair &pair = ControlPairs()[i];

        if (kind > 0 && kind < kTradeKindLimit && value > 0) {
            const int32_t magnitude = value < 0 ? -value : value; /* the original's (v ^ s) - s */
            winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(magnitude));
            gui->SetText(kDialog, pair.textCtrl, buf);

            gui->SetImages(kDialog, pair.imageCtrl, game::GuiKindImages::MaterialImage(kind), 0);

            const KindRecord &record = KindRecords()[kind];
            gui->SetTooltipID(kDialog, pair.imageCtrl, record.tooltipText, record.tooltipText2);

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
        gui->SetControlVisibility(kDialog, kEnableCtrlA, false);
    } else if (CTradingBuildingRole::StatTypeLow() == kTypeSelectsByteA) {
        gui->EnableControl(kDialog, kEnableCtrlB, CTradingBuildingRole::StatByteA() != 0);
        gui->EnableControl(kDialog, kEnableCtrlA, CTradingBuildingRole::StatByteA() != 0);
    } else {
        gui->EnableControl(kDialog, kEnableCtrlB, true);
        gui->EnableControl(kDialog, kEnableCtrlA, true);
    }

    ::GuiRefreshTradeStats::TradeStatsBusyFlag() = 0;
}

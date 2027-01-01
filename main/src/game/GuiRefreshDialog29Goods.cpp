/* game/GuiRefreshDialog29Goods.cpp - GUI refresh of dialog 0x29 (see GuiRefreshDialog29Goods.hpp). Free functions: the owner is not known.
   The mode word 0x794294 is set by CCart::Slot37 (0x15). The three kind tables are indexed by the kind of the local player's record:
   0x5FC4C8 (branch 0x16), 0x5FC504 (branch 0x18) and 0x5FC4F0 (other modes); each entry is 35 dwords (140 bytes) per kind. The
   tooltips of a goods kind are those of game::MaterialTooltip. */
#include "game/info/CVehicleLoadInfo.hpp"
#include "game/MaterialTooltip.hpp"
#include "msvc6.h"
#include "game/GuiRefreshDialog29Goods.hpp"
#include "game/GuiKindImages.hpp"
#include "game/CPlayerManager.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/WinApi.hpp"
#include "resources/CTextManager.hpp"
#include "game/objects/CCart.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {
// BEGIN GENERATED FROM S4_Main.exe (pefile, tools not in repo)
/* 0x5FCAA4: the text control of each goods entry (i = 0..14 of kGoodsCount = 15; the goods table ends at 0x79434C) */
const int32_t kGoodsTextControlIds[15] = {
    0x06B6, 0x06B7, 0x06B8, 0x06B9, 0x06BA, 0x06BB, 0x06BC, 0x06BD,
    0x06BE, 0x06BF, 0x06C0, 0x06C1, 0x06C2, 0x06C3, 0x06C4,
};
/* 0x5FCAA8: the image control of each goods entry (i = 0..14) */
const int32_t kGoodsImageControlIds[15] = {
    0x06C6, 0x06C7, 0x06C8, 0x06C9, 0x06CA, 0x06CB, 0x06CC, 0x06CD,
    0x06CE, 0x06CF, 0x06D0, 0x06D1, 0x06D2, 0x06D3, 0x06D4,
};
// END GENERATED FROM S4_Main.exe

/* the dialog of the panel */
const engine::GuiDialog kDialog29 = engine::GuiDialog::Dialog29;

/* the mode word (0x794294): 0x15 is the cart's snapshot mode, 0x16 and 0x18 are the two special panels */

/* the flags of the panel (bytes, guessed from the writes of CCart::Slot37): 0x79438B (the plan flag, shown on control 0x6B5), 0x79438A
   (the sector match, chooses the image of control 0x6D6 in mode 0x15 and shows 0x6D6 otherwise), 0x794388 (the within-limits flag
   of control 0x6D7) and 0x794389 (the direct-damage flag: the text format of the entries and the counter) */
uint8_t PlanFlag() { return ::game::info::CVehicleLoadInfo::Instance().planFlag; }

/* the garrison counter (0x79438C, two counters) and the global limit sum (0x794390) of CCart::Slot37 */

/* the goods table: fifteen 12-byte entries from 0x794298 (kind, current count, maximum); the loop stops at 0x79434C */
const int kGoodsCount = 15;
int32_t GoodsKind(int i) { return ::game::info::CVehicleLoadInfo::Instance().goods[i].kind; }
int32_t GoodsCurrent(int i) { return ::game::info::CVehicleLoadInfo::Instance().goods[i].current; }
int32_t GoodsMaximum(int i) { return ::game::info::CVehicleLoadInfo::Instance().goods[i].maximum; }

/* the controls of the entries (the tables are generated above) */
int32_t TextControl(int i) { return kGoodsTextControlIds[i]; }
int32_t ImageControl(int i) { return kGoodsImageControlIds[i]; }

/* the tooltip texts of a goods kind */
int32_t TooltipText(int32_t kind) { return game::MaterialTooltip::Of(kind).text; }
int32_t TooltipText2(int32_t kind) { return game::MaterialTooltip::Of(kind).text2; }

/* the per-kind image tables (35 dwords per kind, the kind is the first dword of a player's record at 0x7D19B4 + 48 * player) */
/* one block at 0x5FC4C8 (35 words per kind; table B starts at word 15, table C at word 10) */
constexpr int32_t kKindImages[160] = {
    602, 610, 605, 2246, 2247, 606, 612, 608, 2232, 2233,
    616, 609, 615, 2230, 2231, 617, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 966, 968, 967, 2248, 2249,
    960, 962, 961, 2236, 2237, 959, 965, 964, 2246, 2247,
    969, 970, 963, 2244, 2245, 972, 971, 973, 2230, 2231,
    974, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    980, 982, 981, 2248, 2249, 974, 976, 975, 2236, 2237,
    973, 979, 978, 2246, 2247, 983, 984, 977, 2238, 2239,
    985, 987, 986, 2230, 2231, 988, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1016, 1019, 1018, 2248, 2249, 1000, 1003, 1002, 2236, 2237,
    1004, 1007, 1006, 2246, 2247, 1012, 1015, 1014, 298, 299,
    1008, 1011, 1010, 2230, 2231, 999, 0, 0, 0, 0,
};
int32_t ImageTableA(int32_t kind) { return kKindImages[35u * static_cast<uint32_t>(kind)]; }      /* mode 0x16 */
int32_t ImageTableB(int32_t kind) { return kKindImages[35u * static_cast<uint32_t>(kind) + 15u]; } /* mode 0x18 */
int32_t ImageTableC(int32_t kind) { return kKindImages[35u * static_cast<uint32_t>(kind) + 10u]; } /* other modes */

/* the race of the local player: CPlayerInfo::race (+0x04) of its record 0x7D19B0 + 0x30 * player (the old note called it the kind) */
int32_t LocalPlayerKind()
{
    return game::CPlayerManager::Info(game::CPlayerManager::LocalPlayer()).race;
}

/* the text manager (0xA32A3C); the original does not test it on these paths */
resources::CTextManager *Texts() { return resources::CTextManager::Current(); }

} /* namespace */

/* 0x52E850 (cdecl, no arguments; ret 0): see GuiRefreshDialog29Goods.hpp. The order of the calls is the original's. */
void CC_CDECL S4R_RefreshDialog29Goods(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;

    const int32_t mode = static_cast<int32_t>(::game::roles::settlers::CDonkeyRole::SnapshotSize());
    if (mode == 0x16) {
        gui->SetControlVisibility(kDialog29, ControlWord(GuiButton::TransportEstablishSettlement), false);
        gui->SetControlVisibility(kDialog29, ControlWord(GuiButton::TransportFoundationCart), false);
        gui->SetControlVisibility(kDialog29, ControlWord(GuiButton::TransportUnload), false);
        gui->SetImages(kDialog29, 0x6B4, ImageTableA(LocalPlayerKind()), 0);
        gui->SetText(kDialog29, 0x6B2, Texts()->GetText(0x8C6));
        gui->SetControlVisibility(kDialog29, ControlWord(GuiButton::TransportCrush), false);
    } else if (mode == 0x18) {
        gui->SetControlVisibility(kDialog29, ControlWord(GuiButton::TransportEstablishSettlement), false);
        gui->SetControlVisibility(kDialog29, ControlWord(GuiButton::TransportFoundationCart), false);
        gui->SetControlVisibility(kDialog29, ControlWord(GuiButton::TransportNext), false);
        gui->SetControlVisibility(kDialog29, ControlWord(GuiButton::TransportUnload), false);
        gui->SetImages(kDialog29, 0x6B4, ImageTableB(LocalPlayerKind()), 0);
        gui->SetText(kDialog29, 0x6B2, Texts()->GetText(0x372));
        gui->SetControlVisibility(kDialog29, ControlWord(GuiButton::TransportCrush), false);
    } else {
        gui->SetControlVisibility(kDialog29, ControlWord(GuiButton::TransportUnload), PlanFlag() != 0);
        if (mode == 0x15) {
            gui->SetControlVisibility(kDialog29, ControlWord(GuiButton::TransportFoundationCart), true);
            if (::game::simulation::CCart::ResultCanBecomeFoundationCart() == 0)
                gui->SetImages(kDialog29, ControlWord(GuiButton::TransportFoundationCart), 0x112, 0x113);
            else
                gui->SetImages(kDialog29, ControlWord(GuiButton::TransportFoundationCart), 0x110, 0x111);
        } else {
            gui->SetControlVisibility(kDialog29, ControlWord(GuiButton::TransportFoundationCart), ::game::simulation::CCart::ResultCanBecomeFoundationCart() != 0);
        }
        gui->SetControlVisibility(kDialog29, ControlWord(GuiButton::TransportEstablishSettlement), ::game::simulation::CCart::ResultSettlementSpace() != 0);
        gui->SetImages(kDialog29, 0x6B4, ImageTableC(LocalPlayerKind()), 0);
        gui->SetText(kDialog29, 0x6B2, Texts()->GetText(::game::simulation::CCart::ResultIsFoundationCart() == 0 ? 0x8B6 : 0x373));
        gui->SetControlVisibility(kDialog29, ControlWord(GuiButton::TransportCrush), true);
    }

    /* the fifteen entries: a kind above 0 shows the text, the image and the tooltip; otherwise both controls are hidden */
    for (int i = 0; i < kGoodsCount; ++i) {
        const int32_t kind = GoodsKind(i);
        const int32_t textControl = TextControl(i);
        const int32_t imageControl = ImageControl(i);
        if (kind > 0) {
            char buf[32];
            if (::game::simulation::CCart::ResultIsFoundationCart() != 0)
                engine::winapi::user32::wsprintfA(buf, "%u/%u", static_cast<uint32_t>(GoodsCurrent(i)), static_cast<uint32_t>(GoodsMaximum(i)));
            else
                engine::winapi::user32::wsprintfA(buf, "%u", static_cast<uint32_t>(GoodsCurrent(i)));
            gui->SetText(kDialog29, textControl, buf);
            gui->SetImages(kDialog29, imageControl, game::GuiKindImages::MaterialImage(kind), 0);
            gui->SetTooltipID(kDialog29, imageControl, TooltipText(kind), TooltipText2(kind));
            gui->SetControlVisibility(kDialog29, textControl, true);
            gui->SetControlVisibility(kDialog29, imageControl, true);
        } else {
            gui->SetControlVisibility(kDialog29, textControl, false);
            gui->SetControlVisibility(kDialog29, imageControl, false);
        }
    }

    /* the counter line: "%u/%u" with the limit sum when the direct-damage flag is set, otherwise "%u" */
    char counter[32];
    if (::game::simulation::CCart::ResultIsFoundationCart() != 0)
        engine::winapi::user32::wsprintfA(counter, "%u/%u", static_cast<uint32_t>(static_cast<int32_t>(::game::simulation::CCart::ResultSettlersInside())), static_cast<uint32_t>(static_cast<int32_t>(::game::simulation::CCart::ResultRequiredSettlers())));
    else
        engine::winapi::user32::wsprintfA(counter, "%u", static_cast<uint32_t>(static_cast<int32_t>(::game::simulation::CCart::ResultSettlersInside())));
    gui->SetText(kDialog29, 0x6C5, counter);

    const int32_t endMode = static_cast<int32_t>(::game::roles::settlers::CDonkeyRole::SnapshotSize());
    const bool hidden = endMode == 0x18 || endMode == 0x16;
    gui->SetControlVisibility(kDialog29, 0x6C5, !hidden);
    gui->SetControlVisibility(kDialog29, 0x6D5, !hidden);
}

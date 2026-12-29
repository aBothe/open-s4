/* game/GuiRefreshDialog29Goods.cpp - GUI refresh of dialog 0x29 (see GuiRefreshDialog29Goods.hpp). Free functions: the owner is not known.
   The mode word 0x794294 is set by CCart::Slot37 (0x15). The three kind tables are indexed by the kind of the local player's record:
   0x5FC4C8 (branch 0x16), 0x5FC504 (branch 0x18) and 0x5FC4F0 (other modes); each entry is 35 dwords (140 bytes) per kind. The
   tooltips of a goods kind are the dwords at 0x5FC754 and 0x5FC758 (20 bytes per kind). */
#include "game/info/CVehicleLoadInfo.hpp"
#include "s4.h"
#include "game/GuiRefreshDialog29Goods.hpp"
#include "game/GuiKindImages.hpp"
#include "game/CPlayerManager.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/WinApi.hpp"
#include "resources/CTextManager.hpp"
#include "game/objects/CCart.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"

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
const int kDialog29 = 0x29;

/* the mode word (0x794294): 0x15 is the cart's snapshot mode, 0x16 and 0x18 are the two special panels */

/* the flags of the panel (bytes, guessed from the writes of CCart::Slot37): 0x79438B (the plan flag, shown on control 0x6B5), 0x79438A
   (the sector match, chooses the image of control 0x6D6 in mode 0x15 and shows 0x6D6 otherwise), 0x794388 (the within-limits flag
   of control 0x6D7) and 0x794389 (the direct-damage flag: the text format of the entries and the counter) */
uint8_t PlanFlag() { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CVehicleLoadInfo::s_instance) + 0xFBu)); }

/* the garrison counter (0x79438C, two counters) and the global limit sum (0x794390) of CCart::Slot37 */

/* the goods table: fifteen 12-byte entries from 0x794298 (kind, current count, maximum); the loop stops at 0x79434C */
const int kGoodsCount = 15;
int32_t GoodsKind(int i) { return GAME_VAR(int32_t, (reinterpret_cast<uintptr_t>(&::game::info::CVehicleLoadInfo::s_instance) + 0x8u) + 12u * static_cast<uint32_t>(i)); }
int32_t GoodsCurrent(int i) { return GAME_VAR(int32_t, (reinterpret_cast<uintptr_t>(&::game::info::CVehicleLoadInfo::s_instance) + 0x8u) + 12u * static_cast<uint32_t>(i) + 4u); }
int32_t GoodsMaximum(int i) { return GAME_VAR(int32_t, (reinterpret_cast<uintptr_t>(&::game::info::CVehicleLoadInfo::s_instance) + 0x8u) + 12u * static_cast<uint32_t>(i) + 8u); }

/* the controls of the entries (the tables are generated above) */
int32_t TextControl(int i) { return kGoodsTextControlIds[i]; }
int32_t ImageControl(int i) { return kGoodsImageControlIds[i]; }

/* the per-kind tooltip texts (20 bytes per kind): the dword at 0x5FC754 and the dword at 0x5FC758 */
int32_t TooltipText(int32_t kind) { return GAME_VAR(int32_t, 0x005FC754u + 20u * static_cast<uint32_t>(kind)); }
int32_t TooltipText2(int32_t kind) { return GAME_VAR(int32_t, 0x005FC758u + 20u * static_cast<uint32_t>(kind)); }

/* the per-kind image tables (35 dwords per kind, the kind is the first dword of a player's record at 0x7D19B4 + 48 * player) */
int32_t ImageTableA(int32_t kind) { return GAME_VAR(int32_t, 0x005FC4C8u + 140u * static_cast<uint32_t>(kind)); } /* mode 0x16 */
int32_t ImageTableB(int32_t kind) { return GAME_VAR(int32_t, 0x005FC504u + 140u * static_cast<uint32_t>(kind)); } /* mode 0x18 */
int32_t ImageTableC(int32_t kind) { return GAME_VAR(int32_t, 0x005FC4F0u + 140u * static_cast<uint32_t>(kind)); } /* other modes */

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
        gui->SetControlVisibility(kDialog29, 0x6D7, false);
        gui->SetControlVisibility(kDialog29, 0x6D6, false);
        gui->SetControlVisibility(kDialog29, 0x6B5, false);
        gui->SetImages(kDialog29, 0x6B4, ImageTableA(LocalPlayerKind()), 0);
        gui->SetText(kDialog29, 0x6B2, Texts()->GetText(0x8C6));
        gui->SetControlVisibility(kDialog29, 0x6D8, false);
    } else if (mode == 0x18) {
        gui->SetControlVisibility(kDialog29, 0x6D7, false);
        gui->SetControlVisibility(kDialog29, 0x6D6, false);
        gui->SetControlVisibility(kDialog29, 0x6B1, false);
        gui->SetControlVisibility(kDialog29, 0x6B5, false);
        gui->SetImages(kDialog29, 0x6B4, ImageTableB(LocalPlayerKind()), 0);
        gui->SetText(kDialog29, 0x6B2, Texts()->GetText(0x372));
        gui->SetControlVisibility(kDialog29, 0x6D8, false);
    } else {
        gui->SetControlVisibility(kDialog29, 0x6B5, PlanFlag() != 0);
        if (mode == 0x15) {
            gui->SetControlVisibility(kDialog29, 0x6D6, true);
            if (::game::simulation::CCart::ResultSectorLevels() == 0)
                gui->SetImages(kDialog29, 0x6D6, 0x112, 0x113);
            else
                gui->SetImages(kDialog29, 0x6D6, 0x110, 0x111);
        } else {
            gui->SetControlVisibility(kDialog29, 0x6D6, ::game::simulation::CCart::ResultSectorLevels() != 0);
        }
        gui->SetControlVisibility(kDialog29, 0x6D7, ::game::simulation::CCart::ResultWithinLimits() != 0);
        gui->SetImages(kDialog29, 0x6B4, ImageTableC(LocalPlayerKind()), 0);
        gui->SetText(kDialog29, 0x6B2, Texts()->GetText(::game::simulation::CCart::ResultDirectDamage() == 0 ? 0x8B6 : 0x373));
        gui->SetControlVisibility(kDialog29, 0x6D8, true);
    }

    /* the fifteen entries: a kind above 0 shows the text, the image and the tooltip; otherwise both controls are hidden */
    for (int i = 0; i < kGoodsCount; ++i) {
        const int32_t kind = GoodsKind(i);
        const int32_t textControl = TextControl(i);
        const int32_t imageControl = ImageControl(i);
        if (kind > 0) {
            char buf[32];
            if (::game::simulation::CCart::ResultDirectDamage() != 0)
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
    if (::game::simulation::CCart::ResultDirectDamage() != 0)
        engine::winapi::user32::wsprintfA(counter, "%u/%u", static_cast<uint32_t>(static_cast<int32_t>(::game::simulation::CCart::ResultCounters())), static_cast<uint32_t>(static_cast<int32_t>(::game::simulation::CCart::ResultLimitSum())));
    else
        engine::winapi::user32::wsprintfA(counter, "%u", static_cast<uint32_t>(static_cast<int32_t>(::game::simulation::CCart::ResultCounters())));
    gui->SetText(kDialog29, 0x6C5, counter);

    const int32_t endMode = static_cast<int32_t>(::game::roles::settlers::CDonkeyRole::SnapshotSize());
    const bool hidden = endMode == 0x18 || endMode == 0x16;
    gui->SetControlVisibility(kDialog29, 0x6C5, !hidden);
    gui->SetControlVisibility(kDialog29, 0x6D5, !hidden);
}

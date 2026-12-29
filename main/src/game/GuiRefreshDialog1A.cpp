/* game/GuiRefreshDialog1A.cpp - GUI refresh of dialog 0x1A (see GuiRefreshDialog1A.hpp). Free functions: the owner of the table at 0x7943A0 is
   not known. The owner global 0x7943A4 (EntryOwner) and the kind of an entry are the arguments of the image (OwnerKindImage) and the
   text (TypeText) of game::GuiKindImages. */
#include "game/InGameDialogState.hpp"
#include "game/info/CGoodDistributionInfo.hpp"
#include "s4.h"
#include "game/GuiRefreshDialog1A.hpp"
#include "game/GuiKindImages.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/info/CInfoPanel.hpp"

namespace {

/* the dialog of the entries */
const int kDialog1A = 0x1A;

/* the loop of the original runs over five entries whatever the count (the pointer stops at 0x7943D4) */
const int kEntries = 5;

/* the count of the entries (0x7943A0, signed); the enable flag of the first eight calls is count > 0, and each entry is shown when its index
   is below the count (read on every pass, as the original does) */

/* the owner global (0x7943A4): the first argument of the image and of the text of each entry */
int32_t EntryOwner() { return GAME_VAR(int32_t, (reinterpret_cast<uintptr_t>(&::game::info::CGoodDistributionInfo::s_instance) + 0xCu)); }

/* the entries: 8-byte pairs from 0x7943A8. The first dword (0x7943A8 + 8i) is the kind of the entry (the second argument of the helpers);
   the second dword (0x7943AC + 8i) is the value that the slider shows and that 0xA1823C[i] keeps */
int32_t EntryKind(int32_t i) { return GAME_VAR(int32_t, (reinterpret_cast<uintptr_t>(&::game::info::CGoodDistributionInfo::s_instance) + 0x10u) + 8u * static_cast<uint32_t>(i)); }
int32_t EntryValue(int32_t i) { return GAME_VAR(int32_t, (reinterpret_cast<uintptr_t>(&::game::info::CGoodDistributionInfo::s_instance) + 0x14u) + 8u * static_cast<uint32_t>(i)); }

/* the per-entry dword tables (read-only data): the image control 0x661764, the text control 0x661728, the slider control 0x66173C and the
   visibility control 0x661750. Each has five dwords. */
/* 0x661764: the image control of each entry 0..4 (kEntries), generated */
const int32_t kImageControlIds[5] = {
    0x030F, 0x0310, 0x0311, 0x0312, 0x0313,
};
/* 0x661728: the text control of each entry 0..4, generated */
const int32_t kTextControlIds[5] = {
    0x0320, 0x0321, 0x0322, 0x0323, 0x0324,
};
/* 0x66173C: the slider control of each entry 0..4, generated */
const int32_t kSliderControlIds[5] = {
    0x031B, 0x031C, 0x031D, 0x031E, 0x031F,
};
/* 0x661750: the visibility control of each entry 0..4, generated */
const int32_t kVisibilityControlIds[5] = {
    0x0316, 0x0317, 0x0318, 0x0319, 0x031A,
};
int32_t ImageControl(int32_t i) { return kImageControlIds[i]; }
int32_t TextControl(int32_t i) { return kTextControlIds[i]; }
int32_t SliderControl(int32_t i) { return kSliderControlIds[i]; }
int32_t VisibilityControl(int32_t i) { return kVisibilityControlIds[i]; }

/* the value kept per entry (0xA1823C[i], five dwords; the same array as CInfoPanel::SliderValues) */
int32_t &SliderValue(int32_t i) { return ::game::InGameDialogState::Instance().dialog1ASliderValues[i]; }

} /* namespace */

/* 0x55D780 (cdecl, no arguments; ret 0): see GuiRefreshDialog1A.hpp. The order of the calls is the original's. */
void CC_CDECL S4R_RefreshDialog1ASliders(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;

    /* the eight enable calls on dialog 0x1A: the flag is count > 0 (signed) */
    const bool enable = ::game::info::CInfoPanel::EntryCount() > 0;
    const int32_t kEnabledControls[] = {0x308, 0x309, 0xB40, 0x30A, 0x30B, 0x30C, 0x30D, 0x30E};
    for (const int32_t ctrl : kEnabledControls)
        gui->EnableControl(kDialog1A, ctrl, enable);

    for (int32_t i = 0; i < kEntries; ++i) {
        if (i < ::game::info::CInfoPanel::EntryCount()) {
            SliderValue(i) = EntryValue(i);

            /* the image: SetImages(0x1A, image control, image, 0); the image2 argument 0 is the value that the original leaves on the stack.
               OwnerKindImage takes only its two arguments, so the 0 is not one of them. */
            const int32_t image = game::GuiKindImages::OwnerKindImage(EntryOwner(), EntryKind(i));
            gui->SetImages(kDialog1A, ImageControl(i), image, 0);
            gui->SetControlVisibility(kDialog1A, ImageControl(i), true);

            /* the text control gets the text of the kind, then the slider control is shown with the value (read again, as the original does) */
            const char *const text = game::GuiKindImages::TypeText(EntryOwner(), EntryKind(i));
            gui->SetText(kDialog1A, TextControl(i), text);
            gui->SetControlVisibility(kDialog1A, TextControl(i), true);
            gui->SetControlVisibility(kDialog1A, VisibilityControl(i), true);
            gui->SetControlVisibility(kDialog1A, SliderControl(i), true);
            gui->SetSliderPosition(kDialog1A, SliderControl(i), EntryValue(i));
        } else {
            gui->SetControlVisibility(kDialog1A, ImageControl(i), false);
            gui->SetControlVisibility(kDialog1A, TextControl(i), false);
            gui->SetControlVisibility(kDialog1A, SliderControl(i), false);
            gui->SetControlVisibility(kDialog1A, VisibilityControl(i), false);
            gui->SetSliderPosition(kDialog1A, SliderControl(i), 0);
        }
    }
}

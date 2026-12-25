/* game/GuiRefreshDialog1A.cpp - GUI refresh of dialog 0x1A (see GuiRefreshDialog1A.hpp). Free functions: the owner of the table at 0x7943A0 is
   not known. The names are guesses from the use: the owner global 0x7943A4 and the kind of an entry are the two arguments of the helpers
   0x571720 (image) and 0x571A90 (text). Both helpers are not rebuilt and are called at their original addresses. */
#include "s4.h"
#include "game/GuiRefreshDialog1A.hpp"
#include "engine/IGuiEngine.hpp"

namespace {

/* the dialog of the entries */
const int kDialog1A = 0x1A;

/* the loop of the original runs over five entries whatever the count (the pointer stops at 0x7943D4) */
const int kEntries = 5;

/* the count of the entries (0x7943A0, signed); the enable flag of the first eight calls is count > 0, and each entry is shown when its index
   is below the count (read on every pass, as the original does) */
int32_t EntryCount() { return GAME_VAR(int32_t, 0x007943A0); }

/* the race global (0x7943A4; name a guess: the first argument of the two helpers 0x571720 and 0x571A90, which take (race, type) in
   GuiRefreshBuildings.cpp): the first argument of the two helpers of each entry */
int32_t RaceGlobal() { return GAME_VAR(int32_t, 0x007943A4); }

/* the entries: 8-byte pairs from 0x7943A8. The first dword (0x7943A8 + 8i) is the kind of the entry (the second argument of the helpers);
   the second dword (0x7943AC + 8i) is the value that the slider shows and that 0xA1823C[i] keeps */
int32_t EntryKind(int32_t i) { return GAME_VAR(int32_t, 0x007943A8u + 8u * static_cast<uint32_t>(i)); }
int32_t EntryValue(int32_t i) { return GAME_VAR(int32_t, 0x007943ACu + 8u * static_cast<uint32_t>(i)); }

/* the per-entry dword tables (read-only data): the image control 0x661764, the text control 0x661728, the slider control 0x66173C and the
   visibility control 0x661750. Each has five dwords. */
int32_t ImageControl(int32_t i) { return GAME_VAR(int32_t, 0x00661764u + 4u * static_cast<uint32_t>(i)); }
int32_t TextControl(int32_t i) { return GAME_VAR(int32_t, 0x00661728u + 4u * static_cast<uint32_t>(i)); }
int32_t SliderControl(int32_t i) { return GAME_VAR(int32_t, 0x0066173Cu + 4u * static_cast<uint32_t>(i)); }
int32_t VisibilityControl(int32_t i) { return GAME_VAR(int32_t, 0x00661750u + 4u * static_cast<uint32_t>(i)); }

/* the value kept per entry (0xA1823C[i], five dwords; the same array as CInfoPanel::SliderValues) */
int32_t &SliderValue(int32_t i) { return GAME_VAR(int32_t, 0x00A1823Cu + 4u * static_cast<uint32_t>(i)); }

/* 0x571720 (cdecl, two arguments: the owner and the kind; the caller pops them; the result is the image id). Not rebuilt: called at its address. */
int32_t KindImage(int32_t owner, int32_t kind)
{
    return reinterpret_cast<int32_t(CC_CDECL *)(int32_t, int32_t)>(static_cast<uintptr_t>(0x00571720u))(owner, kind);
}

/* 0x571A90 (cdecl, two arguments: the owner and the kind; the caller pops them; the result is the text). Not rebuilt: called at its address. */
const char *KindText(int32_t owner, int32_t kind)
{
    return reinterpret_cast<const char *(CC_CDECL *)(int32_t, int32_t)>(static_cast<uintptr_t>(0x00571A90u))(owner, kind);
}

} /* namespace */

/* 0x55D780 (cdecl, no arguments; ret 0): see GuiRefreshDialog1A.hpp. The order of the calls is the original's. */
void CC_CDECL S4R_RefreshDialog1ASliders(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;

    /* the eight enable calls on dialog 0x1A: the flag is count > 0 (signed) */
    const bool enable = EntryCount() > 0;
    static const int32_t kEnabledControls[] = {0x308, 0x309, 0xB40, 0x30A, 0x30B, 0x30C, 0x30D, 0x30E};
    for (const int32_t ctrl : kEnabledControls)
        gui->EnableControl(kDialog1A, ctrl, enable);

    for (int32_t i = 0; i < kEntries; ++i) {
        if (i < EntryCount()) {
            SliderValue(i) = EntryValue(i);

            /* the image: SetImages(0x1A, image control, image, 0); the image2 argument 0 is the value that the original leaves on the stack.
               0x571720 reads only its two arguments (checked in the listing), so the 0 is not its third argument. */
            const int32_t image = KindImage(RaceGlobal(), EntryKind(i));
            gui->SetImages(kDialog1A, ImageControl(i), image, 0);
            gui->SetControlVisibility(kDialog1A, ImageControl(i), true);

            /* the text control gets the text of the kind, then the slider control is shown with the value (read again, as the original does) */
            const char *const text = KindText(RaceGlobal(), EntryKind(i));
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

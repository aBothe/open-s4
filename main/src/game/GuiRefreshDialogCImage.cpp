/* game/GuiRefreshDialogCImage.cpp - 0x540B10 (see GuiRefreshDialogCImage.hpp). A free function: the owner is not known. The state kind at
   0x7B8950 is the same global that CStateVictoryScreen reads as its parameter; here it is only read as an int32. */
#include "msvc6.h"
#include "game/GuiRefreshDialogCImage.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"
#include "engine/GuiDialog.hpp"

namespace {

/* the dialog of the image */
constexpr engine::GuiDialog kDialog = engine::GuiDialog::Dialog0C;

/* the images by state kind (1, 2, 3) */
constexpr int32_t kImageForKind1 = 0xFE;
constexpr int32_t kImageForKind2 = 0x100;
constexpr int32_t kImageForKind3 = 0xFF;

/* the state kind (0x7B8950) */

} /* namespace */

/* 0x540B10 (cdecl, no arguments; ret 0): see GuiRefreshDialogCImage.hpp. The original reads the GUI engine (0xA32A0C) only after the
   state check, and calls SetImages on it; a missing engine fails in the same call here. */
void CC_CDECL S4R_RefreshDialogCImage(void)
{
    if (resources::CTextManager::Current() == nullptr)
        return;

    int32_t image;
    switch (::GuiRefreshDialogCImage::StateKind()) {
    case 1: image = kImageForKind1; break;
    case 2: image = kImageForKind2; break;
    case 3: image = kImageForKind3; break;
    default: return;
    }
    /* the control of the image */
    const int32_t imageControl = 0xA00;
    engine::IGuiEngine::Current()->SetImages(kDialog, imageControl, image, 0);
}

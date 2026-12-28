/* game/GuiRefreshDialogCImage.cpp - 0x540B10 (see GuiRefreshDialogCImage.hpp). A free function: the owner is not known. The state kind at
   0x7B8950 is the same global that CStateVictoryScreen reads as its parameter; here it is only read as an int32. */
#include "s4.h"
#include "game/GuiRefreshDialogCImage.hpp"
#include "engine/ForBuild.hpp"
#include "engine/IGuiEngine.hpp"
#include "resources/CTextManager.hpp"

namespace {

/* the dialog of the image */
constexpr int32_t kDialog = 0x0C;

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
    /* the control of the image: 0xA00 in 2.50.1516, 0x9FF in 2.50.1508 (read when called: the build is known only then) */
    const int32_t imageControl = engine::ForBuild<int32_t>(0xA00, 0x9FF);
    engine::IGuiEngine::Current()->SetImages(kDialog, imageControl, image, 0);
}

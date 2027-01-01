/* game/GuiRefreshDialog24Buttons.cpp - 0x564DD0 (see GuiRefreshDialog24Buttons.hpp). A free function: the owner of dialog 0x24 is a guess.
   The enable arguments are passed as bool (the original passes the byte; the flags are 0 or 1). */
#include "msvc6.h"
#include "game/GuiRefreshDialog24Buttons.hpp"
#include "game/states/CStateGame.hpp"
#include "game/states/SGameOptions.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/GuiDialog.hpp"
#include "game/GuiButton.hpp"

using ::game::ControlWord;
using ::game::GuiButton;

namespace {

using namespace game::states::game; /* CStateGame, SGameOptions and the panel controls */

/* the dialog of the buttons */
constexpr engine::GuiDialog kDialog = engine::GuiDialog::Dialog24;

/* the busy flag of the refresh (0xA30CA0) */

void Enable(int32_t ctrl, bool enable)
{
    engine::IGuiEngine::Current()->EnableControl(kDialog, ctrl, enable);
}

void Select(int32_t ctrl)
{
    engine::IGuiEngine::Current()->SelectControl(kDialog, ctrl, true);
}

void ResetRadio(int32_t ctrl)
{
    engine::IGuiEngine::Current()->ResetRadioGroup(kDialog, ctrl);
}

} /* namespace */

/* 0x564DD0 (cdecl, no arguments; ret 0): see GuiRefreshDialog24Buttons.hpp. The GUI engine is read at each call (as the original does). */
void CC_CDECL S4R_RefreshDialog24Buttons(void)
{
    using game::states::game::CStateGame;
    using game::states::game::SGameOptions;
    using namespace game::states::game;
    if (engine::IGuiEngine::Current() == nullptr)
        return;

    ::GuiRefreshDialog24Buttons::Dialog24BusyFlag() = 1;

    const SGameOptions &o = *CStateGame::Current()->Options();
    Enable(ControlWord(GuiButton::GraphicsTextureQualityLow), o.textureQualityLowEnabled != 0);
    Enable(ControlWord(GuiButton::GraphicsTextureQualityHigh), o.textureQualityHighEnabled != 0);
    Enable(ControlWord(GuiButton::GraphicsLandscapeHardwareOff), o.landscapeHardwareOffEnabled != 0);
    Enable(ControlWord(GuiButton::GraphicsLandscapeHardwareOn), o.landscapeHardwareOnEnabled != 0);
    Enable(ControlWord(GuiButton::GraphicsObjectHardwareOff), o.objectHardwareOffEnabled != 0);
    Enable(ControlWord(GuiButton::GraphicsObjectHardwareOn), o.objectHardwareOnEnabled != 0);
    Enable(ControlWord(GuiButton::GraphicsTextureFiltering), (o.textureFilteringEnabled & o.textureFilteringHasObjects) != 0);
    /* 0x481..0x48B: a second control for each button above, enabled with it */
    Enable(0x485, o.textureQualityLowEnabled != 0);
    Enable(0x484, o.textureQualityHighEnabled != 0);
    Enable(0x48B, o.landscapeHardwareOffEnabled != 0);
    Enable(0x48A, o.landscapeHardwareOnEnabled != 0);
    Enable(0x488, o.objectHardwareOffEnabled != 0);
    Enable(0x487, o.objectHardwareOnEnabled != 0);

    if (o.possibleResolutions < 3) {
        Enable(0x483, false);
        Enable(ControlWord(GuiButton::GraphicsResolution1280x1024), false);
    }
    if (o.possibleResolutions < 2) {
        Enable(0x482, false);
        Enable(ControlWord(GuiButton::GraphicsResolution1024x768), false);
    }
    if (o.possibleResolutions < 1) {
        Enable(0x481, false);
        Enable(ControlWord(GuiButton::GraphicsResolution800x600), false);
    }

    ResetRadio(ControlWord(GuiButton::GraphicsResolution1024x768));
    switch (o.screenMode) {
    case engine::ScreenMode::k1024x768: Select(ControlWord(GuiButton::GraphicsResolution1024x768)); break;
    case engine::ScreenMode::k1280x1024: Select(ControlWord(GuiButton::GraphicsResolution1280x1024)); break;
    default: Select(ControlWord(GuiButton::GraphicsResolution800x600)); break;
    }

    /* from here the original calls SelectControl (its register holds 0x5C12B8 after the switch), not EnableControl */
    ResetRadio(ControlWord(GuiButton::GraphicsLandscapeHardwareOff));
    Select(o.landscapeHardware != 0 ? ControlWord(GuiButton::GraphicsLandscapeHardwareOn) : ControlWord(GuiButton::GraphicsLandscapeHardwareOff));
    engine::IGuiEngine::Current()->SelectControl(kDialog, ControlWord(GuiButton::GraphicsTextureFiltering), o.textureFiltering != 0);
    ResetRadio(ControlWord(GuiButton::GraphicsTextureQualityLow));
    Select(o.textureQuality != 0 ? ControlWord(GuiButton::GraphicsTextureQualityHigh) : ControlWord(GuiButton::GraphicsTextureQualityLow));
    ResetRadio(ControlWord(GuiButton::GraphicsObjectHardwareOff));
    Select(o.objectHardware != 0 ? ControlWord(GuiButton::GraphicsObjectHardwareOn) : ControlWord(GuiButton::GraphicsObjectHardwareOff));

    ::GuiRefreshDialog24Buttons::Dialog24BusyFlag() = 0;
}

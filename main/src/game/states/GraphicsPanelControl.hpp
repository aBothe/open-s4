/* game/states/GraphicsPanelControl.hpp - GraphicsPanelControl */
#ifndef S4R_GAME_STATES_GRAPHICSPANELCONTROL_HPP
#define S4R_GAME_STATES_GRAPHICSPANELCONTROL_HPP

namespace game::states::game {

/* the buttons of the graphics panel (dialog 0x24) */
enum GraphicsPanelControl {
    kControlScreenMode1 = 0x48D,
    kControlScreenMode2 = 0x48E,
    kControlScreenMode3 = 0x48F,
    kControlTextureQualityLow = 0x490,
    kControlTextureQualityHigh = 0x491,
    kControlObjectHardwareOff = 0x492,
    kControlObjectHardwareOn = 0x493,
    kControlLandscapeHardwareOff = 0x494,
    kControlLandscapeHardwareOn = 0x495,
    kControlTextureFiltering = 0x496,
};

} /* namespace game::states::game */

#endif

/* game/states/PanelSetting.hpp - PanelSetting */
#pragma once

namespace game::states::game {

/* which setting of the graphics panel changed: the wParam of event 0x1F, the value is its lParam */
enum class PanelSetting : unsigned {
    TextureQuality = 0,
    LandscapeHardware = 1,
    ObjectHardware = 2,
    TextureFiltering = 3,
    ScreenMode = 4,
};

} /* namespace game::states::game */

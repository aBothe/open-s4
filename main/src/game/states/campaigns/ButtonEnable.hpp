/* game/states/campaigns/ButtonEnable.hpp - ButtonEnable */
#ifndef S4R_GAME_STATES_CAMPAIGNS_BUTTONENABLE_HPP
#define S4R_GAME_STATES_CAMPAIGNS_BUTTONENABLE_HPP

#include "msvc6.h"

namespace game::states::addons::aocampaign {

/* EnableControl(dialog, ctrl, progress >= progress of the enable) of the dialog's opening */
struct ButtonEnable {
    int ctrl;
    int progress;
};

} /* namespace game::states::addons::aocampaign */

#endif

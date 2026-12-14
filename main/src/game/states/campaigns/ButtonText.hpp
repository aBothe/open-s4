/* game/states/campaigns/ButtonText.hpp - ButtonText */
#ifndef S4R_GAME_STATES_CAMPAIGNS_BUTTONTEXT_HPP
#define S4R_GAME_STATES_CAMPAIGNS_BUTTONTEXT_HPP

#include "msvc6.h"

namespace game::states::addons::aocampaign {

/* SetText(dialog, ctrl, GetText(text)) of the dialog's opening */
struct ButtonText {
    int ctrl;
    int text;
};

} /* namespace game::states::addons::aocampaign */

#endif

/* game/states/campaigns/ScreenLayout.hpp - ScreenLayout */
#ifndef S4R_GAME_STATES_CAMPAIGNS_SCREENLAYOUT_HPP
#define S4R_GAME_STATES_CAMPAIGNS_SCREENLAYOUT_HPP

#include <stdint.h>
#include "game/states/campaigns/ButtonText.hpp"
#include "game/states/campaigns/ButtonEnable.hpp"

namespace game::states::addons::aocampaign {

/* the constants of one campaign screen (see the .cpp file of each screen) */
struct ScreenLayout {
    int dialog;               /* the dialog of the screen (ShowStartScreen and OpenDialog) */
    int titleCtrl;            /* the title control and its text */
    int titleText;
    const ButtonText *texts;  /* the mission button texts, after the title, in the original's order */
    int textCount;
    const ButtonEnable *enables; /* the mission buttons enabled by the progress */
    int enableCount;
    int firstClickCtrl;       /* click table: control firstClickCtrl + i has the action clickActions[i] */
    const uint8_t *clickActions;
    int clickCount;
    int escCommand;           /* the command Esc sends (not always handled by HandleEvent, see the screens) */
    int missionCommand;       /* the command of a mission button: wParam = the mission */
    int backCommand;          /* the command of the back button (HandleEvent: back to the Add-On campaigns menu) */
    int campaign;             /* the campaign number: the progress argument and the low word of the briefing's param */
    bool introOnFirstMission; /* Trojan only: mission 0 plays the intro video first when ShowVideos is 1 */
};

} /* namespace game::states::addons::aocampaign */

#endif

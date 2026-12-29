/* game/states/campaigns/SCampaignMenuState.hpp - the campaign menu globals shared by the single player campaign screens
 * (Mission CD, Add-On and the 3x3 campaigns); see MenuStateCommon.hpp and AOCampaignCommon.hpp */
#ifndef S4R_SCAMPAIGNMENUSTATE_HPP
#define S4R_SCAMPAIGNMENUSTATE_HPP

#include "msvc6.h"

namespace game::states::campaigns {
struct SCampaignMenuState {
    /* 0x7B44F0: the menu id of the open campaign screen (set by each screen; 8 by CStateCampaign3X3, 0x19 by the 3rd Mission CD,
       0x7 by the dark tribe campaign: the id of the screen, meaning unknown in general) */
    static int &MenuId() { static int value{}; return value; } /* 0x7B44F0 */
    /* 0x7B44F4 + 4 * race, race = 1..3: missions won per race */
    static int &Progress(int race) { static int progress[4]{}; return progress[race]; } /* 0x7B44F4 */
};
}

#endif

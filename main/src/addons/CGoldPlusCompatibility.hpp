/* addons/CGoldPlusCompatibility.hpp - Gold+ compatibility: the older game.lib of the German "Gold+" edition (and of the
 * old CD) used with S4_Main.exe V2.50.1516. Not a class of the game. */
#ifndef S4R_CGOLDPLUSCOMPATIBILITY_HPP
#define S4R_CGOLDPLUSCOMPATIBILITY_HPP

#include <stdint.h>

namespace addons {

/**
 * The exe and the rebuild address GUI controls by id. In the older data the ids from a certain value on are one lower
 * than in the data of V2.50.1516, because the newer data added controls (e.g. the Mission CD 3 main menu button). The
 * sets are otherwise byte for byte equal and the text ids are the same (the newer data only appends texts), so
 * renumbering the loaded set is all that is needed. The add-on GUI sets and the Mayas' set do not differ.
 */
class CGoldPlusCompatibility {
public:
    /* the main menu's Mission CD 3 button, the control that the older data does not have */
    static constexpr uint16_t kMissionCD3Button = 0x9F7;

    /* call after "Menu\GUISetStartscreens.dat" is loaded */
    static void AdaptStartScreensGuiSet(void *guiSet);
    /* call after the GUI set of a race is loaded */
    static void AdaptRaceGuiSet(void *guiSet);

private:
    /* the first control id that is one lower in the older data */
    static constexpr uint16_t kFirstRenumberedStartScreensControl = kMissionCD3Button;
    static constexpr uint16_t kFirstRenumberedRaceControl         = 0xB03;

    enum class GameData { Unknown, Current, GoldPlus };
    static GameData s_gameData; /* what the start screens' GUI set showed */

    static bool IsOlderStartScreensGuiSet(void *guiSet);
    static bool HasOlderGameData();
    static void RenumberControls(void *guiSet, uint16_t firstId);
};

} /* namespace addons */

#endif

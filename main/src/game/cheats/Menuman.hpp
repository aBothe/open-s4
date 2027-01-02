/* game/cheats/Menuman.hpp - not in the original: the menuman, the figurine of the main menu as a specialist (the cheat
 * "!menuman"). It only walks, twice as fast as a pioneer.
 *
 * To the game it is a pioneer that takes no work order: CPioneerRole keeps it on the pioneer's walk order, and the work
 * place of the role, which only a work order writes, holds the mark kMark. The mark is saved with the role, so saves keep
 * their format (the original game loads a menuman as a pioneer). The picture is the rendered figurine
 * (art/menu-figurine), compiled in.
 */
#pragma once

#include "msvc6.h"
#include "game/cheats/NonOriginalCheatsFlag.hpp"

#if S4R_NON_ORIGINAL_CHEATS

namespace game::simulation {
class CSettler;
class ObjectBase;
}
namespace game {
struct GuiPercentRow;
}

namespace game::cheats {

class Menuman {
public:
    static constexpr int kMark = -2; /* CPioneerRole::workPlaceX of a menuman; a new role has -1 */

    static bool IsMenuman(const simulation::ObjectBase &object);

    /* the ticks of the next walk step: 5 and 4 in turn, on average half of a pioneer's 9 */
    static int8_t NextStepDuration(int8_t previous) { return previous == 5 ? 4 : 5; }

    /* a new menuman of the player at the free cell x, y; returns its id, 0 when there are too many settlers */
    static uint32_t Spawn(int x, int y, int player);

    /* replaces the image and palette words of the settler's draw record; frame is the frame of the settler's job,
       jobFrames the number of them */
    /* the menumen of the selection, for the specialist panel (a count of 0: none is shown) */
    static void ShowInSpecialistPanel(const GuiPercentRow &row);

    static void FillImage(const simulation::CSettler &settler, uint32_t frame, uint32_t jobFrames, uintptr_t *out);
};

}

#endif

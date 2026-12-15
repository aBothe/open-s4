/* game/FogRule.hpp - FogRule */
#ifndef S4R_GAME_FOGRULE_HPP
#define S4R_GAME_FOGRULE_HPP

#include "msvc6.h"

namespace game::map {

/* The fog rule of CFogging::ruleMode. */
enum FogRule {
    FogRuleNone = 0,         /* 0 and every value from 3 on: all cells with a grid are visible */
    FogRuleSwitchOnCounter = 1, /* the secondary level applies once switchCounter reaches 15 */
    FogRuleSwitchOnRow = 2,  /* the secondary level applies to rows below switchRow */
};

} /* namespace game::map */

#endif

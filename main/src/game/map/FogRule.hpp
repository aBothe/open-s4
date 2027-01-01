/* game/FogRule.hpp - FogRule */
#pragma once


namespace game::map {

/* The fog rule of CFogging::ruleMode. */
enum FogRule {
    FogRuleNone = 0,         /* 0 and every value from 3 on: all cells with a grid are visible */
    FogRuleSwitchOnCounter = 1, /* the current level applies once switchCounter reaches 15 */
    FogRuleSwitchOnRow = 2,  /* the current level applies to rows below lastChangedRow */
};

} /* namespace game::map */

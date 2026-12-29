/* game/animals/CellValueThresholds.hpp - the three value thresholds of the cell tests of the animal placement (MatchesCell,
   0x50E010, in AnimalSpots.cpp): tests 1..4 compare the cell's value with them. The game's globals at 0x805E38, 0x805E48
   and 0x805E70 (ints); their meaning is not known. */
#ifndef S4R_GAME_ANIMALS_CELLVALUETHRESHOLDS_HPP
#define S4R_GAME_ANIMALS_CELLVALUETHRESHOLDS_HPP

#include "config/ConfigVariables.hpp"
#include "msvc6.h"

namespace game {
namespace animals {

struct CellValueThresholds {
    /* 0x805E38: the threshold A (tests 3 and 4) */
    static int &ThreshA() { return ::config::ConfigVariables::Value(::config::ConfigVariable::ANIMAL_DATA_DEEP_TREES); }
    /* 0x805E48: the threshold B (tests 1 and 2) */
    static int &ThreshB() { return ::config::ConfigVariables::Value(::config::ConfigVariable::ANIMAL_DATA_PLAIN_TREES); }
    /* 0x805E70: the threshold C (tests 2 and 3) */
    static int &ThreshC() { return ::config::ConfigVariables::Value(::config::ConfigVariable::ANIMAL_DATA_LIGHT_TREES); }
};

}
}

#endif

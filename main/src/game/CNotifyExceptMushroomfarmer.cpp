/**
 * @file CNotifyExceptMushroomfarmer.cpp
 * @brief CNotifyExceptMushroomfarmer (namespace game::simulation, vtable 0x5C5318)
 * @details
 *   the filter of slot 0, 0x42E700: 0 for a settler (kind 1) whose word at +0x0C is 0x35, else 1. The notifying caller 0x42E680 stays original. Checked: romans1 seed trace identical with the hook skipped (7 of 7 lines); not triggered in game.
 */

/*
 * game/CNotifyExceptMushroomfarmer.cpp - the filter of slot 0 (0x42E700) of CNotifyExceptMushroomfarmer.
 */
#include "s4.h"
#include "game/CNotifyExceptMushroomfarmer.hpp"
#include "game/objects/ObjectKind.hpp"

namespace game::simulation {

/* the word at +0x0C that the filter tests (a settler type value; the meaning is not known) */
#define NOTIFY_EXCEPT_WORD  0x35

/* 0x42E700 (thiscall, one argument: the object; ret 4): virtual slot 0. The original tests the kind byte (+0x0A, 1 = settler)
   first and then the word at +0x0C; both must match for the result 0. */
int CNotifyExceptMushroomfarmer::Filter(const ObjectBase *object)
{
    if (object->kind == ObjectKind::Settler && object->word0C == NOTIFY_EXCEPT_WORD)
        return 0;
    return 1;
}

}

int CC_THISCALL S4R_CNotifyExceptMushroomfarmer_Filter(game::simulation::CNotifyExceptMushroomfarmer *self, const game::simulation::ObjectBase *object)
{
    return self->Filter(object);
}

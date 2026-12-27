/* game/states/StatDetailEntry.cpp - StatDetailEntry (see StatDetailEntry.hpp): the element destructor 0x535A90, which the
 * CRT calls for each of the 100 entries of the table at exit. */
#include "game/states/StatDetailEntry.hpp"

namespace game::states::menus {

/* 0x535A90 (thiscall, no arguments; ret 0): the second string is released first, then the first one */
void StatDetailEntry::ReleaseStrings()
{
    second.ReleaseShared();
    first.ReleaseShared();
}

} /* namespace game::states::menus */

/* 0x535A90 (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_StatDetailEntry_ReleaseStrings(game::states::menus::StatDetailEntry *self)
{
    self->ReleaseStrings();
    S4R_NO_TAIL_JUMP();
}

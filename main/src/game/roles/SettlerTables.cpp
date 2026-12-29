/* game/roles/SettlerTables.cpp - the access to the entries through SettlerTypeEntry. */
#include "game/roles/SettlerTables.hpp"

namespace game::roles {

SettlerTypeEntry &SettlerTypeEntry::At(unsigned index)
{
    return SettlerTables::Instance().entries[index];
}

}

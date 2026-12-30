/* game/persistence/CUnique.cpp - the two slots of CUnique (CUnique.hpp) */
#include "game/persistence/CUnique.hpp"

#include "game/objects/ObjectBase.hpp"
#include "msvc6_crt.h"

namespace game::persistence {

uint32_t CUnique::StampValue() const
{
    return static_cast<uint32_t>(::game::simulation::ObjectBase::Stamp());
}

void CUnique::Save(io::stream::TextWriter &)
{
    game_purecall();
}

}

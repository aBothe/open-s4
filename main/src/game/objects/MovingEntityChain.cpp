/* The walk over the moving entities of a list (see MovingEntityChain.hpp). */
#include "game/objects/MovingEntityChain.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/simulation/CObjectList.hpp"

namespace game::simulation {

MovingEntityChain::Iterator &MovingEntityChain::Iterator::operator++()
{
    MoveTo(entity->nextListId);
    return *this;
}

void MovingEntityChain::Iterator::MoveTo(uint32_t id)
{
    entity = id != 0 ? static_cast<MovingEntity *>(CObjectList::Instance()[id]) : nullptr;
}

}

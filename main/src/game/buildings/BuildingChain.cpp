/* The walk over a building list (see BuildingChain.hpp). */
#include "game/buildings/BuildingChain.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"

namespace game::buildings {

game::simulation::CBuilding &BuildingChain::Iterator::operator*() const
{
    return *static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id]);
}

BuildingChain::Iterator &BuildingChain::Iterator::operator++()
{
    id = (**this).nextInList;
    Check();
    return *this;
}

void BuildingChain::Iterator::Check()
{
    if (checked && id != 0 && game::simulation::CObjectList::Instance().Get<game::simulation::CBuilding>(id) == nullptr)
        id = 0;
}

}

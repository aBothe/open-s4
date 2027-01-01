/* The walk over the piles of a sector list (see SectorPileChain.hpp). */
#include "game/ecosector/SectorPileChain.hpp"
#include "game/objects/CPile.hpp"
#include "game/simulation/CObjectList.hpp"

namespace game::ecosector {

SectorPileChain::Iterator &SectorPileChain::Iterator::operator++()
{
    MoveTo(pile->word2A);
    return *this;
}

void SectorPileChain::Iterator::MoveTo(uint32_t id)
{
    pile = id != 0 ? game::simulation::CObjectList::Instance().Get<game::simulation::CPile>(id) : nullptr;
}

}

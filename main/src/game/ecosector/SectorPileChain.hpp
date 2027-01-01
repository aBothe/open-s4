#pragma once
#include "msvc6.h"

namespace game::simulation { class CPile; }

namespace game::ecosector {

/* The piles of one sector list (a head in CEcoSector::words130), for range-for: from the head along word2A of each pile.
   The chain ends at 0 and at an id that holds no pile, as the walks of the original do. The next id is read from the
   current pile after the loop body, so a body must not take that pile out of its list. */
class SectorPileChain {
public:
    class Iterator {
    public:
        explicit Iterator(uint32_t first) { MoveTo(first); }
        game::simulation::CPile &operator*() const { return *pile; }
        Iterator &operator++();
        bool operator!=(const Iterator &other) const { return pile != other.pile; }

    private:
        void MoveTo(uint32_t id);

        game::simulation::CPile *pile = nullptr;
    };

    explicit SectorPileChain(uint32_t first) : head(first) {}
    Iterator begin() const { return Iterator(head); }
    Iterator end() const { return Iterator(0); }

private:
    uint32_t head;
};

}

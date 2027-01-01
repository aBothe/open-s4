#pragma once
#include "msvc6.h"

namespace game::simulation { class CBuilding; }

namespace game::buildings {

/* The buildings of one (player, kind) list (CBuildingLists), for range-for: from the head along CBuilding::nextInList.
   The next id is read from the current building after the loop body, as the walks of the original do, so a body must not
   take that building out of its list. */
class BuildingChain {
public:
    class Iterator {
    public:
        Iterator(uint32_t first, bool stopsAtOtherKind) : id(first), checked(stopsAtOtherKind) { Check(); }
        game::simulation::CBuilding &operator*() const;
        Iterator &operator++();
        bool operator!=(const Iterator &) const { return id != 0; }

    private:
        void Check();

        uint32_t id;
        bool checked;
    };

    explicit BuildingChain(uint32_t first, bool stopsAtOtherKind = false) : head(first), checked(stopsAtOtherKind) {}

    /* the same chain, ending before an id that is empty or holds another kind; without this every entry is taken for a
       building, as by the walks of the original that test nothing */
    BuildingChain UpToOtherKind() const { return BuildingChain(head, true); }

    bool IsEmpty() const { return head == 0; }
    Iterator begin() const { return Iterator(head, checked); }
    Iterator end() const { return Iterator(0, false); }

private:
    uint32_t head;
    bool checked;
};

}

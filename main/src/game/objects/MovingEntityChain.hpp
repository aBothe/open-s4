#pragma once
#include "msvc6.h"

namespace game::simulation {

class MovingEntity;

/* The moving entities of one list, for range-for: from the head id along nextListId to the end at 0. The objects are read
   from CObjectList without a null or kind test, as the walks of the original do. The next id is read from the current
   entity after the loop body, so a body must not take that entity out of its list. Walks that stop at another kind or
   relink the entities stay written out. */
class MovingEntityChain {
public:
    class Iterator {
    public:
        explicit Iterator(uint32_t first) { MoveTo(first); }
        MovingEntity &operator*() const { return *entity; }
        Iterator &operator++();
        bool operator!=(const Iterator &other) const { return entity != other.entity; }

    private:
        void MoveTo(uint32_t id);

        MovingEntity *entity = nullptr;
    };

    explicit MovingEntityChain(uint32_t first) : head(first) {}
    Iterator begin() const { return Iterator(head); }
    Iterator end() const { return Iterator(0); }

private:
    uint32_t head;
};

}

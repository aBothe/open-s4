/*
 * util/MinHeap.cpp - SiftUp (0x51A0D0) and SiftDown (0x51A120) of the path search's open list (MinHeap.hpp).
 */
#include "s4.h"
#include "util/MinHeap.hpp"

namespace util {

/* 0x51A0D0 (thiscall, one argument: the index; ret 4): the parent's key is larger than the moving key, so the parent moves
   down; the sentinel at 0 stops the loop (its key is the smallest). */
void MinHeap::SiftUp(int index)
{
    Item moving = At(index);
    int i = index;
    int parent = i >> 1;
    while (At(parent).key > moving.key) {
        At(i) = At(parent);
        i = parent;
        parent >>= 1;
    }
    At(i) = moving;
}

/* 0x51A120 (thiscall, one argument: the index; ret 4): the child with the smaller key (the second one only when it is inside
   the count) moves up while the moving key is larger than its key. Children exist while i <= count / 2. */
void MinHeap::SiftDown(int index)
{
    int size = count;
    int half = size >> 1;
    Item moving = At(index);
    int i = index;
    while (i <= half) {
        int child = 2 * i;
        if (child < size && At(child).key > At(child + 1).key)
            child++;
        if (moving.key <= At(child).key)
            break;
        At(i) = At(child);
        i = child;
    }
    At(i) = moving;
}

}

void CC_THISCALL S4R_MinHeap_SiftUp(util::MinHeap *self, int index) { self->SiftUp(index); }
void CC_THISCALL S4R_MinHeap_SiftDown(util::MinHeap *self, int index) { self->SiftDown(index); }

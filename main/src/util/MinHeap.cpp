/**
 * @file MinHeap.cpp
 * @brief util::MinHeap (guess: the binary min-heap of (key, value) pairs; the open list of the path search at 0x8079E0; namespace util)
 * @details
 *   SiftUp 0x51A0D0 (move up while the parent's key is larger) and SiftDown 0x51A120 (move down to the smaller child). Callers: the search loop around 0x519530 and 0x519600 (original). Checked: 2015 hooks, checkrets 0 mismatches; romans1 seed trace identical with the two hooks skipped (7 of 7 lines); the heap is called in romans1 (checked with a temporary counter, removed).
 */

/*
 * util/MinHeap.cpp - SiftUp (0x51A0D0) and SiftDown (0x51A120) of the path search's open list (MinHeap.hpp).
 */
#include "msvc6.h"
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

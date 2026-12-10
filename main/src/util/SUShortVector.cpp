/* SUShortVector.cpp - SUShortVector (SUShortVector.hpp): the std::vector<unsigned short> of the eco sectors */
#include "s4.h"
#include "util/SUShortVector.hpp"

using util::SUShortVector;

void SUShortVector::PushBack(uint16_t value)
{
    if (end - last >= 1) {
        *last++ = value;
        return;
    }
    int size   = (int)Size();
    int growth = (first && size > 1) ? size : 1;
    int total  = size + growth;
    uint16_t *mem = (uint16_t *)operator new((size_t)(total < 0 ? 0 : total) * 2);
    for (int i = 0; i < size; i++)
        mem[i] = first[i];
    mem[size] = value;
    operator delete(first);
    end   = mem + total;
    first = mem;
    last  = mem + size + 1;
}

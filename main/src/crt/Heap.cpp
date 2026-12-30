/* crt/Heap.cpp - operator new on the UCRT's heap, with MSVCRT.DLL's loop over the new handler. */
#include "crt/Msvcrt.hpp"

#include <stdlib.h>

extern "C" int __cdecl _callnewh(size_t size);

namespace crt {

void *__cdecl OperatorNew(size_t bytes)
{
    for (;;) {
        void *const block = malloc(bytes);
        if (block != nullptr)
            return block;
        if (_callnewh(bytes) == 0)
            return nullptr;
    }
}

} /* namespace crt */

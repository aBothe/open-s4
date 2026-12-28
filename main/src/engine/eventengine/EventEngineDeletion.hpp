/*
 * EventEngineDeletion.hpp - the two memory services the deleting destructors of EventEngine.dll call (engine::eventengine::
 * EventEngineDeletion). Names are guesses from the listing. Free is the DLL's operator delete, 0x18401F18; it forwards to the CRT free
 * the same way EvnHandleList::FreeNode does. DestroyArray is the CRT loop at 0x18401FE6 (stdcall, ret 0x10): it calls the element
 * destructor, thiscall with the element in ECX, for count elements from the last one down, and has an SEH frame of its own.
 */
#ifndef S4R_EVENTENGINE_EVENTENGINEDELETION_HPP
#define S4R_EVENTENGINE_EVENTENGINEDELETION_HPP

#include "msvc6.h"

namespace engine {
namespace eventengine {

class EventEngineDeletion {
public:
    /* 0x18401F18 (cdecl, one argument, ret 0): operator delete of the DLL */
    static void Free(void *block);
    /* 0x18401FE6 (stdcall, ret 0x10): destructor(element) for count elements of elementSize bytes, starting at array + count *
     * elementSize - elementSize and going back to array */
    static void DestroyArray(void *array, unsigned elementSize, unsigned count, void (CC_THISCALL *destructor)(void *));
};

} /* namespace eventengine */
} /* namespace engine */

#endif

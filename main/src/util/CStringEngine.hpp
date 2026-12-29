/* util/CStringEngine.hpp - the interface of a string table (RTTI CStringEngine, vtable 0x5F4DAC; the base of CStringEngineEx,
   vtable 0x5F4DA0). Slot 0 is the destructor, slot 1 (Lookup) is pure in the original (0x5B037A, the game's _purecall). */
#ifndef S4R_CSTRINGENGINE_HPP
#define S4R_CSTRINGENGINE_HPP

#include <stdint.h>

namespace util {

class CStringEngine {
public:
    virtual ~CStringEngine() {}
    /* the text of an id; the implementation returns the empty string for a missing id */
    virtual const char *Lookup(int32_t index) = 0;
};

}

#endif

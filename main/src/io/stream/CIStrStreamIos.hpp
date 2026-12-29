/* io/stream/CIStrStreamIos.hpp - the virtual base ios_base of a std::istrstream as S4_Main's copy of the class has it: the
   layout of MSVCP60's ios_base as far as CIStrStream uses it, and the one virtual slot. The object is at +0x58 of the stream,
   so slot 0 is a plain virtual, not a destructor: it frees the block that starts before this. The class name is a guess. */
#ifndef S4R_CISTRSTREAMIOS_HPP
#define S4R_CISTRSTREAMIOS_HPP

#include "msvc6.h"

namespace io {
namespace stream {

class CIStrStreamIos final {
public:
    virtual void *DeletingDestructor(uint32_t flags); /* 0x455180 (slot 0; thiscall, ret 4) */

    int         state;
    uint32_t    exceptMask;
};

}
}

#endif

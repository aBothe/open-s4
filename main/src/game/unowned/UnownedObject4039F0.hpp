/* game/unowned/UnownedObject4039F0.hpp - the object of 0x4039F0: its class is not known; an io::CFile is its member at +4 */
#ifndef S4R_UNOWNEDOBJECT4039F0_HPP
#define S4R_UNOWNEDOBJECT4039F0_HPP

#include "io/CFile.hpp"
#include "msvc6.h"

namespace game::unowned {

struct UnownedObject4039F0 {
    uint32_t unknown00;
    uint32_t file[1]; /* +0x04: the CFile starts here */

    io::CFile *File() { return reinterpret_cast<io::CFile *>(file); }
};
static_assert(offsetof(UnownedObject4039F0, file) == 4, "file");

}

/* 0x4039F0 (thiscall, no arguments; ret 0): the destructor body of the io::CFile at +4 of the owner (ecx, class unknown) */
void   CC_THISCALL S4R_CFile_DestroyMemberAt4(void *owner);

#endif

/* game/IScriptFile.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_ISCRIPTFILE_HPP
#define S4R_ISCRIPTFILE_HPP

#include "msvc6.h"

/* the interface of a script file of the game (RTTI IScriptFile, vtable 0x5D6634): the data and its size */
namespace game::script {
class IScriptFile {
public:
    virtual ~IScriptFile() noexcept(false) {}
    virtual const void *Data() = 0; /* slot 1 (0x487bc0 for CStdScriptFile) */
    virtual unsigned    Size() = 0; /* slot 2 (0x487bd0 for CStdScriptFile) */

    /* 0x487B50 (vtable slot 0 of the original vtable 0x5D6634; thiscall, one stack argument; ret 4): stores the vtable,
     * frees the object when bit 0 of flags is set, returns this */
    void *DeletingDestructor(uint8_t flags);

    /* 0x487B40 (thiscall, no arguments; ret 0): the base-part store of the interface: stores the vptr 0x5D6634 and nothing else */
    void SetVtableOnly();
};
}

void *CC_THISCALL S4R_IScriptFile_DeletingDestructor(game::script::IScriptFile *self, uint8_t flags); /* 0x487B50 */
void CC_THISCALL S4R_IScriptFile_SetVtableOnly(game::script::IScriptFile *self); /* 0x487B40 */

#endif
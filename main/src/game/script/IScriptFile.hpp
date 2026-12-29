/* game/script/IScriptFile.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_ISCRIPTFILE_HPP
#define S4R_ISCRIPTFILE_HPP

#include "msvc6.h"

namespace game::script {

/* the interface of a script file of the game (RTTI IScriptFile, vtable 0x5D6634): the data and its size. Slot 0 is the
 * destructor, slots 1 and 2 are pure in the original; CStdScriptFile implements them. */
class IScriptFile {
public:
    virtual ~IScriptFile() noexcept(false) {}
    virtual const void *Data() = 0; /* slot 1 */
    virtual unsigned    Size() = 0; /* slot 2 */
};

}

#endif

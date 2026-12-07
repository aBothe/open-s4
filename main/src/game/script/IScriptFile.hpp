/* game/IScriptFile.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_ISCRIPTFILE_HPP
#define S4R_ISCRIPTFILE_HPP

#include "msvc6.h"

/* the interface of a script file of the game (RTTI IScriptFile, vtable 0x5D6634): the data and its size */
namespace game::script {
class IScriptFile {
public:
    virtual ~IScriptFile() {}
    virtual const void *Data() = 0; /* slot 1 (0x487bc0 for CStdScriptFile) */
    virtual unsigned    Size() = 0; /* slot 2 (0x487bd0 for CStdScriptFile) */
};
}

#endif
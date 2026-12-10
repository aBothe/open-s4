/* resources/CTextManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CTEXTMANAGER_HPP
#define S4R_CTEXTMANAGER_HPP

#include "msvc6.h"

/* language text table: vfunc 1 = text of a text id */
namespace resources {
class CTextManager {
public:
    /* g_pTextManager (0xA32A3C): the pointer variable of the language text table (reference: the game assigns it) */
    static CTextManager *&Current() { return GAME_VAR(CTextManager *, 0x00A32A3C); }
    const char *GetText(int id) { return ((const char *(CC_THISCALL *)(CTextManager *, int))VFUNC(this, 1))(this, id); }
};
}
#define FUN_004f4ed0_CTextManager_ctor ((resources::CTextManager * (CC_THISCALL *)(void *, int))0x004F4ED0)

#endif

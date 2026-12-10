/* addons/CRegistry.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CREGISTRY_HPP
#define S4R_CREGISTRY_HPP

#include "msvc6.h"

/* CRegistry.cpp */

/* the game's registry access (the object at 0x7D20A0, *0x65D728; its virtual function 0 is KeyExists) */
namespace addons {
class CRegistry {
public:
    /* g_pRegistry (0x65D728): the pointer variable of the registry object (0x7D20A0), reference: assigned at start-up */
    static CRegistry *&Current() { return GAME_VAR(CRegistry *, 0x0065D728); }
    bool KeyExists(const char *key); /* 0x4f3020: can HKLM\key be opened for reading? */
};
}
bool CC_THISCALL S4R_Registry_KeyExists(void *self, const char *key);

#endif

/* addons/CRegistry.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CREGISTRY_HPP
#define S4R_CREGISTRY_HPP

#include "msvc6.h"

/* CRegistry.cpp */

/* the game's registry access (the object at 0x7D20A0, *0x65D728; its virtual function 0 is KeyExists) */
/* hook thunk of addons::CRegistry::SetVtableOnly (0x004F3070) */
void CC_CDECL S4R_CRegistry_SetVtableOnly();

namespace addons {
class CRegistry {
public:
    static inline const uint32_t kVtable = 0x005E9034u; /* stored at +0x00 of the object */
    /* the global object, its vptr only (0x7D20A0 in the original; the store at 0x004F3070 writes it) */
    static uint32_t &Object() { static uint32_t vptr{}; return vptr; }

    /* 0x004F3070 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
    static void SetVtableOnly();
    /* g_pRegistry (0x65D728): the pointer variable of the registry object (0x7D20A0), reference: assigned at start-up */
    static CRegistry *&Current() { static CRegistry *current = reinterpret_cast<CRegistry *>(&Object()); return current; }
    bool KeyExists(const char *key); /* 0x4f3020: can HKLM\key be opened for reading? */
};
}
bool CC_THISCALL S4R_Registry_KeyExists(void *self, const char *key);

#endif

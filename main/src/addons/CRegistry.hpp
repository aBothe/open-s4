/* addons/CRegistry.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CREGISTRY_HPP
#define S4R_CREGISTRY_HPP

#include "msvc6.h"

/* CRegistry.cpp */

/* hook thunk of addons::CRegistry::SetVtableOnly (0x004F3070): the rebuilt start-up constructs the object in place */
void CC_CDECL S4R_CRegistry_SetVtableOnly();

namespace addons {
/* the game's registry access (RTTI CRegistry, vtable 0x5E9034 in the exe with one slot: KeyExists, slot 0; no destructor) */
class CRegistry {
public:
    /* the global object at 0x7D20A0 (it holds only the vtable pointer; the word is zeroed at start-up) */
    static CRegistry &Object()
    {
        static_assert(sizeof(CRegistry) == 4, "CRegistry size");
        static uint32_t vptrWord{};
        return *reinterpret_cast<CRegistry *>(&vptrWord);
    }

    /* 0x004F3070 (cdecl, no arguments; ret 0): constructs the global object in place (the compiler stores the vtable) */
    static void SetVtableOnly();
    /* g_pRegistry (0x65D728): the pointer variable of the registry object (0x7D20A0), reference: assigned at start-up */
    static CRegistry *&Current() { static CRegistry *current = &Object(); return current; }

    /* 0x4f3020 (slot 0; thiscall, one stack argument; ret 4): can HKLM\key be opened for reading? */
    virtual bool KeyExists(const char *key);
};
}
bool CC_THISCALL S4R_Registry_KeyExists(void *self, const char *key);

#endif

/* CGame_InitNetwork.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The network-initialisation state of the game (RTTI name .?AVCGame_InitNetwork@@, vtable 0x603D50). Its deleting
 * destructor is 0x573940. Its body (0x573960) stores the vtable of its base class game::states::CGameState (0x5D816C)
 * and does nothing else.
 */
#ifndef S4R_CGAME_INITNETWORK_HPP
#define S4R_CGAME_INITNETWORK_HPP

#include "msvc6.h"

class CGame_InitNetwork {
public:
    /* 0x573960 (thiscall, no stack argument): stores the base class vtable 0x5D816C (CGameState). */
    void DtorBody();

    /* 0x573940 (vtable slot 0 of 0x603D50; thiscall, one stack argument; ret 4): runs DtorBody, then frees the object
     * (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);
};

void *CC_THISCALL S4R_CGame_InitNetwork_DeletingDestructor(CGame_InitNetwork *self, uint8_t flags); /* 0x573940 */

#endif

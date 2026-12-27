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
    const void *vptr;   /* +0x00: vtable 0x603D50 (stored by Construct) */

    /* 0x573960 (thiscall, no stack argument): stores the base class vtable 0x5D816C (CGameState). */
    void DtorBody();

    /* 0x573700 (thiscall, one stack argument: the ini name, a const char * or null; ret 4; returns this): the constructor, see
     * CGame_InitNetwork_Construct.cpp */
    CGame_InitNetwork *Construct(const char *iniName);
    /* 0x5736A0 (cdecl, one stack argument: the ini name; ret 0; returns the new object or null): game_new(4) and Construct */
    static CGame_InitNetwork *Create(const char *iniName);

    /* 0x573940 (vtable slot 0 of 0x603D50; thiscall, one stack argument; ret 4): runs DtorBody, then frees the object
     * (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);

    /* 0x573970 (vtable slot 1 of 0x603D50; thiscall, no stack argument, ret; returns bool; the name is a guess): counts in
     * 0xA31270; past 1000 it resets the count and calls the graphics engine's ShowFrame (stdcall, engine at 0xA32A08). Then,
     * when the network object (0xA32A38) is set, it calls 0x57C860 on it. Returns true. this is not used. */
    bool PumpFrame();

    /* 0x5739B0 (vtable slot 2 of 0x603D50; thiscall, one stack argument, ret 4; returns bool; the name is a guess): a message
     * whose kind (+4) is 0xFA1 returns true; kind 0x18 appends an entry to the list at 0x7B93CC, counts it in 0x7B93D0 and sets
     * the byte 0x7B93DC to 1; any other kind returns false. */
    bool HandleMessage(const void *message);
};

void *CC_THISCALL S4R_CGame_InitNetwork_DeletingDestructor(CGame_InitNetwork *self, uint8_t flags); /* 0x573940 */
bool CC_THISCALL S4R_CGame_InitNetwork_PumpFrame(CGame_InitNetwork *self); /* 0x573970 */
bool CC_THISCALL S4R_CGame_InitNetwork_HandleMessage(CGame_InitNetwork *self, const void *message); /* 0x5739B0 */
CGame_InitNetwork *CC_THISCALL S4R_CGame_InitNetwork_Construct(CGame_InitNetwork *self, const char *iniName); /* 0x573700 (ret 4) */
CGame_InitNetwork *CC_CDECL S4R_CGame_InitNetwork_Create(const char *iniName); /* 0x5736A0 (ret 0) */

#endif

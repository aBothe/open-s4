/* CGame_InitNetwork.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The network-initialisation state of the game (RTTI name .?AVCGame_InitNetwork@@, vtable 0x603D50). It derives from
 * game::states::CGameState (vtable 0x5D816C). The original vtable, slot by slot: 0 deleting destructor (0x573940), 1 the
 * frame step (PumpFrame, 0x573970) which is CGameState::Run, 2 the message handler (0x5739B0) which is
 * CGameState::HandleEvent. The object is 4 bytes: the vptr only.
 */
#ifndef S4R_CGAME_INITNETWORK_HPP
#define S4R_CGAME_INITNETWORK_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"

class CGame_InitNetwork final : public game::states::CGameState {
public:
    /* 0x573940 (vtable slot 0 of 0x603D50; thiscall, one stack argument; ret 4): the destructor. The compiler's virtual
     * destructor is the deleting destructor of the slot. The base body is empty, as the original's (it stores only the
     * base vtable). */
    virtual ~CGame_InitNetwork() noexcept(false) {}

    /* 0x573700 (thiscall, one stack argument: the ini name, a const char * or null; ret 4; returns this): the constructor
     * body, see CGame_InitNetwork_Construct.cpp (the vptr is set by the C++ constructor) */
    CGame_InitNetwork *Construct(const char *iniName);
    /* 0x5736A0 (cdecl, one stack argument: the ini name; ret 0; returns the new object or null): game_new(4), placement
     * new and Construct */
    static CGame_InitNetwork *Create(const char *iniName);

    /* 0x573940 (thiscall, one stack argument; ret 4): the original's deleting destructor body: runs the destructor, then
     * frees the object (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);

    /* 0x573970 (vtable slot 1 of 0x603D50; thiscall, no stack argument, ret; returns bool; the name is a guess, it is the
     * CGameState::Run of the state): counts in 0xA31270; past 1000 it resets the count and calls the graphics engine's
     * ShowFrame (stdcall, engine at 0xA32A08). Then, when the network object (0xA32A38) is set, it calls 0x57C860 on it.
     * Returns true. */
    bool Run() override;

    /* 0x5739B0 (vtable slot 2 of 0x603D50; thiscall, one stack argument, ret 4; returns bool; the name is a guess, it is the
     * CGameState::HandleEvent of the state): a message whose kind (+4, the type of the event) is 0xFA1 returns true; kind
     * 0x18 appends an entry to the list at 0x7B93CC, counts it in 0x7B93D0 and sets the byte 0x7B93DC to 1; any other kind
     * returns false. */
    bool HandleEvent(const engine::CEvn_Event *message) override;
};

static_assert(sizeof(CGame_InitNetwork) == 4, "CGame_InitNetwork is the vptr only (the factory's 4-byte object)");

void *CC_THISCALL S4R_CGame_InitNetwork_DeletingDestructor(CGame_InitNetwork *self, uint8_t flags); /* 0x573940 */
bool CC_THISCALL S4R_CGame_InitNetwork_PumpFrame(CGame_InitNetwork *self); /* 0x573970 (the Run slot) */
bool CC_THISCALL S4R_CGame_InitNetwork_HandleMessage(CGame_InitNetwork *self, const void *message); /* 0x5739B0 (the HandleEvent slot) */
CGame_InitNetwork *CC_THISCALL S4R_CGame_InitNetwork_Construct(CGame_InitNetwork *self, const char *iniName); /* 0x573700 (ret 4) */
CGame_InitNetwork *CC_CDECL S4R_CGame_InitNetwork_Create(const char *iniName); /* 0x5736A0 (ret 0) */

#endif

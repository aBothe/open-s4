/* game/net/CNet_Event.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CNET_EVENT_HPP
#define S4R_CNET_EVENT_HPP

#include "msvc6.h"

/* CNet_Event.cpp */

/* The network event (RTTI CNet_Event, vtable 0x603F70). Its base is engine::CEvn_Event (EventEngine.dll), whose vtable
   is an import at 0x5C10A8. The original's destructor body only stores the two vtables; the base destructor is not called. */
namespace game::net {
class CNet_Event {
public:
    /* CNet_Event's vtable (stored at +0x00 of the event) */
    static inline const uint32_t kVtable = EXE_ADDRESS(0x00603F70u);

    /* 0x574EF0 (thiscall, no stack argument; plain ret): stores the vtable 0x603F70, then the imported CEvn_Event vtable */
    void DestructBody();

    /* 0x574F00 (vtable slot 2; thiscall, one stack argument; ret 4; returns this): the deleting destructor. It runs the
       destructor body, then deletes the object (operator delete at 0x5AFEF6) when bit 0 of flags is set. */
    CNet_Event *DeletingDestructor(uint8_t flags);
};
}

game::net::CNet_Event *CC_THISCALL S4R_CNet_Event_DeletingDestructor(game::net::CNet_Event *self, uint8_t flags); /* 0x574F00 */
void CC_THISCALL S4R_CNet_Event_DestructBody(game::net::CNet_Event *self); /* 0x574EF0 (thiscall; plain ret) */

#endif

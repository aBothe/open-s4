/* game/CTutorial.hpp - the tutorial object (RTTI ".?AVCTutorial@@", vtable 0x005D7FBC). It is the fixed global object at 0x007B3F98.
 * The vptr store (0x004BBE20) and virtual slot 0 (0x004BC040, the event handler) are rebuilt here. */

#ifndef S4R_CTUTORIAL_HPP

#define S4R_CTUTORIAL_HPP



#include "msvc6.h"



class CTutorial {

public:

    static const uint32_t kVtable = 0x005D7FBC; /* stored at +0x00 of the object */

    static const uint32_t kInstance = 0x007B3F98; /* the global object */

    /* the event record that the second argument of HandleEvent points to (only the fields the slot reads) */
    struct Message {
        uint32_t unknown00; /* +0x00: not read by the slot */
        int32_t  kind;      /* +0x04: the event kind, the switch key of the slot */
        int32_t  a;         /* +0x08 */
        int32_t  b;         /* +0x0C */
    };



    /* 0x004BBE20 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */

    static void SetVtableOnly();

    /* 0x004BC040 (thiscall, two stack arguments: out, msg; ret 8): virtual slot 0. Switches on msg->kind and calls the
       script manager's event handlers (see the .cpp). The this pointer is not read. Always returns 0. */
    int32_t HandleEvent(int32_t *out, const Message *msg);

private:

    /* 0x004BC580 (cdecl, no arguments; ret 0; the result is al): original, not rebuilt */
    static uint8_t AnySelectedFlag1();
    /* 0x004BC620 (cdecl, no arguments; ret 0; the result is eax): original, not rebuilt */
    static int32_t SelectedFlag8Word();
    /* the int at +offset of the script manager object (0x7792A0), read at each use */
    static int32_t ManagerInt(uint32_t offset);

};

static_assert(sizeof(CTutorial::Message) == 0x10, "CTutorial::Message is four dwords");



/* hook thunk of CTutorial::SetVtableOnly (0x004BBE20) */

void CC_CDECL S4R_CTutorial_SetVtableOnly();

/* hook thunk of CTutorial::HandleEvent (0x004BC040, virtual slot 0) */

int32_t CC_THISCALL S4R_CTutorial_HandleEvent(CTutorial *self, int32_t *out, const CTutorial::Message *msg);



#endif

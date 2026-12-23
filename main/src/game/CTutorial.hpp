/* game/CTutorial.hpp - the tutorial object (RTTI ".?AVCTutorial@@", vtable 0x005D7FBC). It is the fixed global object at 0x007B3F98.
 * The vptr store (0x004BBE20) and virtual slot 0 (0x004BC040, the event handler) are rebuilt here. */

#ifndef S4R_CTUTORIAL_HPP

#define S4R_CTUTORIAL_HPP



#include "msvc6.h"



class CTutorial {

public:

    static const uint32_t kVtable = 0x005D7FBC; /* stored at +0x00 of the object */

    static const uint32_t kInstance = 0x007B3F98; /* the global object */

    /* the global object (0x007B3F98) */
    static CTutorial &Instance() { return *reinterpret_cast<CTutorial *>(static_cast<uintptr_t>(kInstance)); }

    /* +0x00: the vtable pointer (kVtable) */
    uint32_t vtable;

    /* +0x04: cleared by Teardown; no other use is known */
    uint32_t unknown04;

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

    /* 0x004BBFD0 (thiscall, no arguments; ret 0): the teardown. Clears +0x04, calls 0x4BC6D0 and 0x4BC020 (not rebuilt; neither reads
       ecx), sets dialog 0x24 to be not ignored, clears the control status callback, and unregisters the global object (0x7B3F98) as
       an event handle with the event engine. The handle argument is the global object, not this, as in the original. */
    void Teardown();

private:

    /* the int at +offset of the script manager object (0x7792A0), read at each use */
    static int32_t ManagerInt(uint32_t offset);

};

static_assert(sizeof(CTutorial::Message) == 0x10, "CTutorial::Message is four dwords");
static_assert(offsetof(CTutorial, unknown04) == 0x04, "CTutorial::unknown04");



/* hook thunk of CTutorial::SetVtableOnly (0x004BBE20) */

void CC_CDECL S4R_CTutorial_SetVtableOnly();

/* hook thunk of CTutorial::HandleEvent (0x004BC040, virtual slot 0) */

int32_t CC_THISCALL S4R_CTutorial_HandleEvent(CTutorial *self, int32_t *out, const CTutorial::Message *msg);

/* hook thunk of CTutorial::Teardown (0x004BBFD0, thiscall, ret 0) */
void CC_THISCALL S4R_CTutorial_Teardown(CTutorial *self);



#endif

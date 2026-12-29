/* game/CTutorial.hpp - the tutorial object (RTTI ".?AVCTutorial@@", vtable 0x005D7FBC). It is the fixed global object at 0x007B3F98.
 * The vptr store (0x004BBE20) and virtual slot 0 (0x004BC040, the event handler) are rebuilt here. */

#ifndef S4R_CTUTORIAL_HPP

#define S4R_CTUTORIAL_HPP



#include "msvc6.h"



class CTutorial {

public:

    static inline const uint32_t kVtable = 0x005D7FBCu; /* stored at +0x00 of the object */

    /* the global object and its tables (0x7B3F98 to 0x7B42AB in the original), one block */
    struct Globals {
        uint32_t object[4];
        uint32_t controlBits[0x5E];
        uint32_t flags[0x5E];
        uint32_t stateWords[3];
        uint32_t flagWord;
        uint32_t testRunning;            /* the byte is used */
    };
    static Globals &State() { static Globals state{}; return state; }

    /* the global object (0x007B3F98) */
    static CTutorial &Instance() { return reinterpret_cast<CTutorial &>(State().object); }
    /* the byte at 0x7B42A8: set to 1 before a test and kept when the test fails, 0 after the test (the name is a guess) */
    static uint8_t &TestRunning() { return reinterpret_cast<uint8_t &>(State().testRunning); }
    /* the dwords at 0x7B4298, 0x7B429C, 0x7B42A0 (cleared by ClearStateTables); their meaning is not known yet */
    static uint32_t &StateWord0() { return State().stateWords[0]; }
    static uint32_t &StateWord1() { return State().stateWords[1]; }
    static uint32_t &StateWord2() { return State().stateWords[2]; }
    /* the dword at 0x7B42A4: a bit set per flag by SetFlag22 (bit index & 0x1F) */
    static uint32_t &FlagWord() { return State().flagWord; }
    /* the flag table at 0x007B4120 (0x5D dwords; ClearFlag clears its bits): dword `index` (the game words 0x7B416C, 0x7B419C,
       0x7B41A4, 0x7B4194 and 0x7B41F4 of the tutorial's flag setup are dwords 19, 31, 33, 29 and 53 of it) */
    static uint32_t &FlagDword(uint32_t index) { return State().flags[index]; }

    /* +0x00: the vtable pointer (kVtable) */
    uint32_t vtable;

    /* +0x04: cleared by Teardown and Init; no other use is known */
    uint32_t unknown04;

    /* +0x08: the handle that the event sender returned for SetHandle (the sender's slot 10); released by ReleaseHandle
       (slot 9); zero when nothing is held. The name is a guess from the two functions. */
    uint32_t handle;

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

    /* 0x004BBFD0 (thiscall, no arguments; ret 0): the teardown. Clears +0x04, calls ClearStateTables and ResetGuiSize, sets dialog
       0x24 to be not ignored, clears the control status callback, and unregisters the global object (0x7B3F98) as an event handle
       with the event engine. The handle argument is the global object, not this, as in the original. */
    void Teardown();

    /* 0x004BC6D0 (cdecl, no arguments; ret 0): clears the tutorial's state globals: 0x7B4298 and 0x7B429C, the 0x5D dwords from
       0x7B4120 (the rep stosd), then 0x7B42A0 and 0x7B42A4. Returns 0: the original's eax is zero at its ret (the xor at the start,
       which the stores keep), so the port returns it as well. */
    static int32_t ClearStateTables();

    /* 0x004BC020 (cdecl, no arguments; ret 0): the GUI object (0xA32A0C) is resized with (-1, -1, -1, -1). The eax left by the GUI
       export is not a value of the original's own, so the port returns nothing. */
    static void ResetGuiSize();

    /* 0x004BC7D0 (cdecl, one stack argument; ret 0): sets bit index of the one-dword flag word 0x007B42A4, when index < 0x16
       (the flag numbers are the tutorial's; the eax left at the ret is the word's address or the caller's value, so void). */
    static void SetFlag22(uint32_t index);

    /* 0x004BC800 and 0x004BC840 (both the same body: stdcall, one argument; ret 4): clears bit index of the flag table at 0x007B4120
       (2955 bits, 0x5D dwords), when index < 0xB8B. The eax left at the ret is not a value of the original's own, so void. */
    static void ClearFlag(uint32_t index);

    /* 0x004BBE30 (thiscall, no arguments; ret 0; returns eax = 0): the tutorial's start. Fills the control bit table
       (0x7B3FA8, 0x5D dwords) with ones, sets the GUI's dialog 0x24 to be ignored, sets the two control status callbacks
       (0x4BBEB0, then 0x4BBF10 after the second ignore call), resizes the GUI, registers the global object as an event handle,
       clears the state tables and the +0x04 and +0x08 fields. */
    int32_t Init();

    /* 0x004BC880 (thiscall, two stack arguments; ret 8): releases the held handle when there is one (ReleaseHandle's slot 9
       call), then stores the sender's slot 10 result (0x39, first, second) in handle. */
    void SetHandle(int32_t first, int32_t second);

    /* 0x004BC8C0 (thiscall, no arguments; ret 0): when handle is not zero, the sender's slot 9 gets it and handle is cleared. */
    void ReleaseHandle();

    /* 0x004BBEB0 (stdcall, five arguments; ret 0x14; the GUI's control status callback, set by Init): the control bit of
       `control` in the control bit table (0x007B3FA8) is set when `enable` (the fourth argument) is not zero, else cleared.
       The first, third and fifth arguments are not used. The ret leaves `enable` in al (the original does not change al), so the
       port returns it as a byte. */
    static uint8_t CtrlStatusA(uint32_t unusedFirstArgument, uint32_t control, uint32_t unusedSecondArgument, uint8_t enable, uint32_t unusedThirdArgument);

    /* 0x004BBF10 (stdcall, five arguments; ret 0x14; the second control status callback, set by Init). The fifth argument `gate`
       is tested with 6: when neither bit 1 nor bit 2 is set, the control bit of `control` follows `enable` (the fourth argument):
       set when not zero, else cleared (the table 0x007B3FA8). Then the result is true when the bit `stateBit` is set in 0x007B4298 or
       the bit `flagBit` in 0x007B42A4; otherwise it is the negation of the bit `control` in 0x007B4120. */
    static bool CtrlStatusB(uint32_t stateBit, uint32_t control, uint32_t flagBit, uint8_t enable, uint8_t gate);

private:

    /* the int at +offset of the script manager object (0x7792A0), read at each use */
    static int32_t ManagerInt(uint32_t offset);

    /* the event sender (the object at +0x24 of the event manager whose pointer is the global at 0xA32A28); its slots 9 and 10
       take the handle. The same offset is used by CVehicle.cpp and CManakopter.cpp. */
    static void *EventSender();

};

static_assert(sizeof(CTutorial::Message) == 0x10, "CTutorial::Message is four dwords");
static_assert(offsetof(CTutorial, unknown04) == 0x04, "CTutorial::unknown04");
static_assert(offsetof(CTutorial, handle) == 0x08, "CTutorial::handle");



/* hook thunk of CTutorial::SetVtableOnly (0x004BBE20) */

void CC_CDECL S4R_CTutorial_SetVtableOnly();

/* hook thunk of CTutorial::HandleEvent (0x004BC040, virtual slot 0) */

int32_t CC_THISCALL S4R_CTutorial_HandleEvent(CTutorial *self, int32_t *out, const CTutorial::Message *msg);

/* hook thunk of CTutorial::Teardown (0x004BBFD0, thiscall, ret 0) */
void CC_THISCALL S4R_CTutorial_Teardown(CTutorial *self);

/* hook thunk of CTutorial::ClearStateTables (0x004BC6D0, cdecl, ret 0; returns eax = 0) */
int32_t CC_CDECL S4R_CTutorial_ClearStateTables();

/* hook thunk of CTutorial::ResetGuiSize (0x004BC020, cdecl, ret 0) */
void CC_CDECL S4R_CTutorial_ResetGuiSize();

/* hook thunk of CTutorial::SetFlag22 (0x004BC7D0, cdecl, ret 0) */
void CC_CDECL S4R_CTutorial_SetFlag22(uint32_t index);

/* hook thunk of CTutorial::ClearFlag (0x004BC800 and 0x004BC840, stdcall, ret 4) */
void CC_STDCALL S4R_CTutorial_ClearFlag(uint32_t index);

/* hook thunk of CTutorial::Init (0x004BBE30, thiscall, ret 0; returns 0) */
int32_t CC_THISCALL S4R_CTutorial_Init(CTutorial *self);

/* hook thunk of CTutorial::SetHandle (0x004BC880, thiscall, ret 8) */
void CC_THISCALL S4R_CTutorial_SetHandle(CTutorial *self, int32_t first, int32_t second);

/* hook thunks of the two control status callbacks (stdcall, five arguments, ret 0x14) */
uint8_t CC_STDCALL S4R_CTutorial_CtrlStatusA(uint32_t unusedFirstArgument, uint32_t control, uint32_t unusedSecondArgument, uint8_t enable, uint32_t unusedThirdArgument); /* 0x004BBEB0 */
bool CC_STDCALL S4R_CTutorial_CtrlStatusB(uint32_t stateBit, uint32_t control, uint32_t flagBit, uint8_t enable, uint8_t gate); /* 0x004BBF10 */

/* hook thunk of CTutorial::ReleaseHandle (0x004BC8C0, thiscall, ret 0) */
void CC_THISCALL S4R_CTutorial_ReleaseHandle(CTutorial *self);



#endif

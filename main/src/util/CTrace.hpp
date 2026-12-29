/* util/CTrace.hpp - the CTrace class (RTTI name CTrace, vtable 0x5F4FE0). Its one virtual function is the scalar deleting destructor
   (vtable slot 0, 0x4F68E0). Layout: +0 the vtable, +4 a serial, +8 a value, +0xC the next trace in the global list. The globals:
   0x7D27E4 is the last serial handed out (named by Register), 0x7D27E8 is the number of traces registered (the print routine 0x4F6970
   shows it), 0x7D27EC is the head of the list of all registered traces. Nothing unlinks an object. */
#ifndef S4R_CTRACE_HPP
#define S4R_CTRACE_HPP

#include "msvc6.h"

class CTrace {
public:
    /* the object starts with the vptr (the class's own vtable); the constructor leaves the other fields as they are */
    CTrace() {}

    /* vtable slot 0 (0x4F68E0): the deleting destructor; the object is freed when the call asks for it */
    virtual ~CTrace() {}

    /* +4: the serial of this trace (from LastSerial) */
    uint32_t serial;
    /* +8: the value given to Register */
    uint32_t value;
    /* +0xC: the trace registered before this one */
    CTrace *next;

    /* the globals of the trace list (names are guesses from their use) */
    static uint32_t &LastSerial() { static uint32_t serial{}; return serial; }
    static uint32_t &RegisteredCount() { static uint32_t count{}; return count; }
    static CTrace *&ListHead() { static CTrace *head{}; return head; }
    /* the log stream of all traces, an std::ofstream (0x7D2738 in the original; the virtual base is at +0x58) */
    static uint8_t *LogStream() { alignas(8) static uint8_t stream[0xB0]{}; return stream; }

    /* 0x4F6900 (thiscall, one argument that is not read; ret 4): constructs the trace in place (the constructor stores the vptr
       only) and returns the object (eax). The argument is unused by the original; its meaning is not known. */
    CTrace *Init(uint32_t unused);

    /* 0x4F6910 (thiscall, one argument: the value; ret 4): the serial is the last serial plus one (also stored in the global), the
       count goes up by one, the value is stored and the object is put at the head of the trace list. */
    void Register(uint32_t value);

    /* 0x4F6930 (thiscall, one argument that is not read; ret 4): the list link of Register. The old head goes to +0xC, this object
       becomes the head. Register falls through to the same code in the original. */
    void LinkAtHead(uint32_t unused);

    /* 0x4F6960 (thiscall, one argument: the source trace; ret 4): copies the source's value (+8) into this object and returns this
       (eax). The serial, the count and the list link are not touched. */
    CTrace *CopyValueFrom(const CTrace *source);

    /* 0x4F69F0 (thiscall, no arguments; ret 0; returns the log stream in eax): writes one log line to the global log stream at
       0x7D2738: the time (width 8), the thread id (width 9), this serial (width 6), the registered count (width 6), two spaces, then
       the value as text, or "<unknown object type>" when the value is null. */
    void *WriteLogLine();
};

/* the hook entries (thiscall) */
CTrace *CC_THISCALL S4R_CTrace_Init(CTrace *self, uint32_t unused);
void CC_THISCALL S4R_CTrace_Register(CTrace *self, uint32_t value);
void CC_THISCALL S4R_CTrace_LinkAtHead(CTrace *self, uint32_t unused);
CTrace *CC_THISCALL S4R_CTrace_CopyValueFrom(CTrace *self, const CTrace *source);
void *CC_THISCALL S4R_CTrace_WriteLogLine(CTrace *self); /* 0x4F69F0 (thiscall, ret 0; eax = the log stream) */

static_assert(offsetof(CTrace, serial) == 0x4, "CTrace::serial");
static_assert(offsetof(CTrace, value) == 0x8, "CTrace::value");
static_assert(offsetof(CTrace, next) == 0xC, "CTrace::next");
static_assert(sizeof(CTrace) == 0x10, "CTrace");

#endif

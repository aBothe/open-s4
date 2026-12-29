/* util/CTrace.hpp - the CTrace class (RTTI name CTrace, vtable 0x5F4FE0; one virtual function, the scalar deleting destructor
   0x4F68E0). Layout: +0 the vtable, +4 a serial, +8 a value, +0xC the next trace in the global list. The globals: 0x7D27E4 is the
   last serial handed out (named by Register), 0x7D27E8 is the number of traces registered (the print routine 0x4F6970 shows it),
   0x7D27EC is the head of the list of all registered traces. Nothing unlinks an object. */
#ifndef S4R_CTRACE_HPP
#define S4R_CTRACE_HPP

#include "msvc6.h"

class CTrace {
public:
    /* the vtable pointer (0x5F4FE0 for CTrace itself) */
    uintptr_t vtable;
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

    /* 0x4F6950 (thiscall, no arguments; ret): the base destructor. It only stores the CTrace vtable (0x5F4FE0) into the object, so a
       derived object is left with the CTrace vtable. The deleting destructor 0x4F68E0 calls it first. */
    void BaseDestructor();

    /* 0x4F68E0 (thiscall, one argument: the flags; ret 4; slot 0 of the vtable): the scalar deleting destructor. Runs BaseDestructor,
       then frees the object (0x5AFEF6) when bit 0 of the flags is set. Returns this. */
    CTrace *DeletingDestructor(uint32_t flags);

    /* 0x4F6900 (thiscall, one argument that is not read; ret 4): stores the CTrace vtable into the object and returns the object
       (eax). The argument is unused by the original; its meaning is not known. */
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
void CC_THISCALL S4R_CTrace_BaseDestructor(CTrace *self);
CTrace *CC_THISCALL S4R_CTrace_DeletingDestructor(CTrace *self, uint32_t flags);
CTrace *CC_THISCALL S4R_CTrace_Init(CTrace *self, uint32_t unused);
void CC_THISCALL S4R_CTrace_Register(CTrace *self, uint32_t value);
void CC_THISCALL S4R_CTrace_LinkAtHead(CTrace *self, uint32_t unused);
CTrace *CC_THISCALL S4R_CTrace_CopyValueFrom(CTrace *self, const CTrace *source);
void *CC_THISCALL S4R_CTrace_WriteLogLine(CTrace *self); /* 0x4F69F0 (thiscall, ret 0; eax = the log stream) */

#endif

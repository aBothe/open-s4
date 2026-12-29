/* game/CNetInputProcessor.hpp - the network input processor (RTTI ".?AVCNetInputProcessor@@", vtable 0x005D7B6C).
 * The object is a vptr only (size 4). It was the fixed global at 0x00795920 of the original; the rebuild keeps it in DLL
 * storage (Instance()), constructed by ConstructInstance (the start-up code runs the hook of SetVtableOnly, 0x4B87D0).
 * The command dispatch (Process) is virtual slot 0 of the class, as in the original vtable. */
#ifndef S4R_CNETINPUTPROCESSOR_HPP
#define S4R_CNETINPUTPROCESSOR_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"

class CNetInputProcessor {
public:
    /* the object (DLL storage, not an address of the exe; the original's 0x795920 is no longer read or written) */
    static CNetInputProcessor *Instance()
    {
        alignas(8) static uint8_t storage[sizeof(CNetInputProcessor)]{};
        return reinterpret_cast<CNetInputProcessor *>(storage);
    }

    /* 0x4B87D0 (cdecl, no arguments; ret 0): constructs the object at Instance(); the vptr is the one of the class */
    static void ConstructInstance();

    /* 0x4B7BB0 (virtual slot 0 of 0x5D7B6C; thiscall, one stack argument: the CEvn_Logic command; ret 4; no result).
       `this` is not used (ecx is overwritten on entry). The sync trace line 0x65153C goes to the ring at 0x65D588 for every
       type; then the game commands 0x1389..0x13BC dispatch on the type (the others do nothing). The original's EH frame is
       not reproduced: it has no catch block and no destructor runs on the normal path. */
    virtual void Process(engine::CEvn_Logic *event);
};

static_assert(sizeof(CNetInputProcessor) == 4, "CNetInputProcessor is the vptr only");

/* hook thunk of CNetInputProcessor::ConstructInstance (0x4B87D0; cdecl; ret 0) */
void CC_CDECL S4R_CNetInputProcessor_SetVtableOnly();
/* hook thunk of CNetInputProcessor::Process (0x4B7BB0; thiscall, one stack argument; ret 4) */
void CC_THISCALL S4R_CNetInputProcessor_Process(CNetInputProcessor *self, engine::CEvn_Logic *event);

#endif

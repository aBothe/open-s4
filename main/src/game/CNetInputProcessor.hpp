/* game/CNetInputProcessor.hpp - the network input processor (RTTI ".?AVCNetInputProcessor@@", vtable 0x005D7B6C).
 * It is the fixed global object at 0x00795920; the vptr store (SetVtableOnly) and the command dispatch (Process, virtual
 * slot 0) are rebuilt here. */
#ifndef S4R_CNETINPUTPROCESSOR_HPP
#define S4R_CNETINPUTPROCESSOR_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"

class CNetInputProcessor {
public:
    static inline const uint32_t kVtable = 0x005D7B6Cu; /* stored at +0x00 of the object */
    /* the global object, its vptr only */
    static uint32_t &Object() { static uint32_t vptr{}; return vptr; }

    /* 0x4B87D0 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
    static void SetVtableOnly();

    /* 0x4B7BB0 (virtual slot 0 of 0x5D7B6C; thiscall, one stack argument: the CEvn_Logic command; ret 4; no result).
       `this` is not used (ecx is overwritten on entry). The sync trace line 0x65153C goes to the ring at 0x65D588 for every
       type; then the game commands 0x1389..0x13BC dispatch on the type (the others do nothing). The original's EH frame is
       not reproduced: it has no catch block and no destructor runs on the normal path. */
    void Process(engine::CEvn_Logic *event);
};

/* hook thunk of CNetInputProcessor::SetVtableOnly (0x4B87D0) */
void CC_CDECL S4R_CNetInputProcessor_SetVtableOnly();
/* hook thunk of CNetInputProcessor::Process (0x4B7BB0; thiscall, one stack argument; ret 4) */
void CC_THISCALL S4R_CNetInputProcessor_Process(CNetInputProcessor *self, engine::CEvn_Logic *event);

#endif

/* VtableShells_Sweep1.hpp - hook entries for the destructor bodies and the vtable-only constructor shells of the classes
 * CWorldManager (0x4015D0 destructor body, already in the class), CS4InvalidMapException (0x4041D0 destructor body; 0x404210 a
 * ret-4 store of its vtable) and the three CPersistence error classes (0x408990, 0x4089A0, 0x4089B0: stores of their vtables).
 * Each original stores the vtable of its class and returns this in eax (the constructor shells) or runs the class's DtorBody. */
#ifndef S4R_VTABLESHELLS_SWEEP1_HPP
#define S4R_VTABLESHELLS_SWEEP1_HPP

#include "msvc6.h"
#include "CWorldManager.hpp"
#include "CS4InvalidMapException.hpp"

void CC_THISCALL S4R_CWorldManager_DtorBody_4015D0(CWorldManager *self); /* 0x4015D0 (thiscall, no stack argument; ret 0) */
void CC_THISCALL S4R_CS4InvalidMapException_DtorBody_4041D0(CS4InvalidMapException *self); /* 0x4041D0 (thiscall; ret 0) */
void *CC_THISCALL S4R_CS4InvalidMapException_StoreVtableReturnThis_404210(CS4InvalidMapException *self, uint32_t ignoredArgument); /* 0x404210 (ret 4) */
void *CC_THISCALL S4R_SerialErrorStoreVtableReturnThis_408990(void *self, uint32_t ignoredArgument); /* 0x408990 (ret 4) */
void *CC_THISCALL S4R_ErrorStoreVtableReturnThis_4089A0(void *self, uint32_t ignoredArgument); /* 0x4089A0 (ret 4) */
void *CC_THISCALL S4R_BadClassIdStoreVtableReturnThis_4089B0(void *self, uint32_t ignoredArgument); /* 0x4089B0 (ret 4) */

#endif

/**
 * @file VtableShells_Sweep1.cpp
 * @brief Destructor bodies and copy constructor shells of CWorldManager, CS4InvalidMapException and the CPersistence errors
 *        (VtableShells_Sweep1.hpp).
 */
#include "game/persistence/SerialError.hpp"
#include "game/persistence/BadClassID.hpp"
#include "msvc6.h"
#include "BBSupportImports.h"
#include "VtableShells_Sweep1.hpp"

/* 0x4015D0: the destructor body of CWorldManager (stores its vtable and runs ReleaseGlobals, 0x4018E0; the original tail-jumps to it) */
void CC_THISCALL S4R_CWorldManager_DtorBody_4015D0(CWorldManager *self)
{
    self->CWorldManager::~CWorldManager();
    S4R_NO_TAIL_JUMP();
}

/* 0x4041D0 (thiscall; ret 0): the destructor body of CS4InvalidMapException (the original tail-jumps to the base's) */
void CC_THISCALL S4R_CS4InvalidMapException_DtorBody_4041D0(CS4InvalidMapException *self)
{
    BBSupportExceptionDestruct(self); /* all the destructor does; kept a tail jump, as the original */
}

/* The copy constructors that the throw infos name (each thiscall, one stack argument, the source, not read; ret 4;
 * returns this): an object is its vptr only */

/* 0x404210 */
void *CC_THISCALL S4R_CS4InvalidMapException_StoreVtableReturnThis_404210(CS4InvalidMapException *self, uint32_t ignoredArgument)
{
    (void)ignoredArgument;
    ::new (static_cast<void *>(self)) CS4InvalidMapException;
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x408990 */
void *CC_THISCALL S4R_SerialErrorStoreVtableReturnThis_408990(void *self, uint32_t ignoredArgument)
{
    (void)ignoredArgument;
    ::new (self) game::persistence::SerialError;
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x4089A0 */
void *CC_THISCALL S4R_ErrorStoreVtableReturnThis_4089A0(void *self, uint32_t ignoredArgument)
{
    (void)ignoredArgument;
    ::new (self) game::persistence::Error;
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x4089B0 */
void *CC_THISCALL S4R_BadClassIdStoreVtableReturnThis_4089B0(void *self, uint32_t ignoredArgument)
{
    (void)ignoredArgument;
    ::new (self) game::persistence::BadClassID;
    S4R_NO_TAIL_JUMP();
    return self;
}

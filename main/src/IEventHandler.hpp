/* IEventHandler.hpp - the base of CGameHost and game::CInputProcessor: a handler table at +4 (a block of function
 * pointers that the dispatch list reads). Original vtable 0x5D7608: slot 0 the deleting destructor (0x4A99A0), slot 1 pure.
 * The class name is a guess. */
#ifndef S4R_IEVENTHANDLER_HPP
#define S4R_IEVENTHANDLER_HPP

#include "msvc6.h"

class IEventHandler {
public:
    /* for construction in place: only the vtable is set, the members keep what the object holds */
    struct KeepFields {};
    explicit IEventHandler(KeepFields) {}

    /* slot 0 (0x4A99A0): frees the handler table (not cleared, no null test) */
    virtual ~IEventHandler();
    /* slot 1: stores the function pointers into handlerTable; returns the table */
    virtual void *InstallHandlerTable() = 0;

    const void **handlerTable; /* +0x04 */
};

/* 0x4A99A0 (thiscall, one stack argument: the flags; ret 4; returns this) */
void *CC_THISCALL S4R_IEventHandler_DeletingDestructor(IEventHandler *self, uint8_t flags);
/* 0x4A9980 (thiscall, no arguments; ret 0): the destructor, the unwind action of the derived constructors */
void CC_THISCALL S4R_IEventHandler_Destruct(IEventHandler *self);

#endif

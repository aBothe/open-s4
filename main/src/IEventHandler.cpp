/* IEventHandler.cpp - the destructor of the event handler base (see the header) */
#include "msvc6.h"
#include "IEventHandler.hpp"
#include "msvc6_runtime.hpp"

IEventHandler::~IEventHandler()
{
    msvc6::OperatorDelete(handlerTable);
}

void *CC_THISCALL S4R_IEventHandler_DeletingDestructor(IEventHandler *self, uint8_t flags)
{
    self->IEventHandler::~IEventHandler();
    if (flags & 1)
        msvc6::OperatorDelete(self);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return self;
}

void CC_THISCALL S4R_IEventHandler_Destruct(IEventHandler *self)
{
    self->IEventHandler::~IEventHandler();
    S4R_NO_TAIL_JUMP();
}

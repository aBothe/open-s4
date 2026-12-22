/**
 * @file CGuiEventHandler.cpp
 * @brief CGuiEventHandler (vtable 0x602040): the deleting destructor (slot 1, 0x55F7F0) and slot 2 (0x560930).
 */

/*
 * CGuiEventHandler.cpp - vtable slot 1 (0x55F7F0): push esi; mov esi, ecx; call the body 0x55F810; if bit 0 of the argument is
 * set, operator delete (0x5AFEF6) of the object; return the object (ret 4). Slot 2 (0x560930): xor eax, eax; ret (no argument,
 * returns 0). The body 0x55F810 is the original code; it is called through its address.
 */
#include "s4.h"
#include "CGuiEventHandler.hpp"

/* 0x55F810 (thiscall, no arguments; ret 0): the body of the destructor (original code): stores the vtable 0x602040 and clears
 * the fields */
#define CGUI_EVENT_HANDLER_BODY ((void (CC_THISCALL *)(void *))0x0055F810)
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) ((void (CC_CDECL *)(void *))0x005AFEF6)((block))

/* 0x55F7F0 (vtable slot 1; thiscall, one argument: flags; ret 4) */
CGuiEventHandler *CGuiEventHandler::DeletingDestructor(uint32_t flags)
{
    CGUI_EVENT_HANDLER_BODY(this);
    if ((flags & 1) != 0)
        OPERATOR_DELETE(this);
    return this;
}

/* 0x560930 (vtable slot 2; thiscall, no arguments; ret 0): eax = 0 */
int32_t CGuiEventHandler::Slot2()
{
    return 0;
}

CGuiEventHandler *CC_THISCALL S4R_CGuiEventHandler_DeletingDestructor(CGuiEventHandler *self, uint32_t flags)
{
    CGuiEventHandler *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CGuiEventHandler_Slot2(CGuiEventHandler *self)
{
    int32_t result = self->Slot2();
    S4R_NO_TAIL_JUMP();
    return result;
}

/*
 * EcoNodeList_Destruct.cpp - the destructor entry 0x19802C20 of EcoNodeList, a single jump to Clear (0x19802E40).
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine::economyai {

/* 0x19802C20 (thiscall, ret 0): jmp 0x19802E40 */
void EcoNodeList::Destruct()
{
    Clear();
}

void CC_THISCALL S4R_EcoNodeList_Destruct(EcoNodeList *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */

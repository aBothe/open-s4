/*
 * EcoCandidateEntry_Destruct.cpp - the empty destructor body 0x19802130 of EcoCandidateEntry.
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoCandidateEntry.hpp"

namespace engine {
namespace economyai {

/* 0x19802130 (thiscall, ret 0): a plain ret */
void EcoCandidateEntry::Destruct()
{
}

void CC_THISCALL S4R_EcoCandidateEntry_Destruct(EcoCandidateEntry *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

} /* namespace economyai */
} /* namespace engine */

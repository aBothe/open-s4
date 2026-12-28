/*
 * EcoBaseRecordCalls.hpp - calls shared by the EconomyAI.dll record classes (EcoBudgetEstimate, EcoPairDistance,
 * EcoScoredRecord, EcoTaskRecord). Every record starts with the base record of the DLL: vtable 0x198160D0, +4 and +8
 * (the base constructor 0x19802C90 zeroes them). The base constructor is outside the range of this port and is called by
 * its original address.
 */
#ifndef S4R_ECONOMYAI_ECOBASERECORDCALLS_HPP
#define S4R_ECONOMYAI_ECOBASERECORDCALLS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

/* the vtable of the base record (the constant stored by 0x19802C90 and by every "reset to base" body) */
constexpr uint32_t kBaseRecordVtable = 0x198160D0u;

/* 0x19802C90 (thiscall, ret 0): base constructor. Stores kBaseRecordVtable, +4 = 0, +8 = 0. */
inline void ConstructBaseRecord(void *self)
{
    reinterpret_cast<void (CC_THISCALL *)(void *)>(0x19802C90u)(self);
}

/* 0x19805090, 0x19805270, 0x19805A40, 0x19806050, 0x19806CF0 and 0x19806E10 (the last one after its work): store the base
 * vtable only. Each derived record's destructor steps down to the base vtable this way before it frees its memory. */
inline void StepDownToBaseRecordVtable(void *self)
{
    *reinterpret_cast<uint32_t *>(self) = kBaseRecordVtable;
}

} /* namespace engine::economyai */

#endif

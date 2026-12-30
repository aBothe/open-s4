/*
 * EcoKindEightRecord.cpp - the constructor of EcoKindEightRecord (see EcoKindEightRecord.hpp). The destructor 0x19805270 only
 * stores the base vtable.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoKindEightRecord.hpp"

namespace engine::economyai {

namespace {

/* the record kind and subKind the constructor stores */
constexpr int32_t kKindEightRecordKind = 8;
constexpr int32_t kKindEightRecordSubKind = 2;

} /* namespace */

/* 0x19805220 (thiscall, ret 0; returns this):
 *   base constructor; [esi]=0x19816194; [esi+0x20]=0; [esi+0x2C]=0; [esi+0x40]=0; [esi+0x10]=8; [esi+0x14]=2;
 *   byte [esi+0x3C]=1 */
EcoKindEightRecord::EcoKindEightRecord()
{
    storedValue = 0;
    shortage = 0;
    countdown = 0;
    kind = kKindEightRecordKind;
    subKind = kKindEightRecordSubKind;
    buildingsReadyFlag = 1;
}

} /* namespace engine::economyai */

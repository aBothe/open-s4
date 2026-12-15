/**
 * @file CAIScripting.cpp
 * @brief CAIScripting (namespace game::ai): the no-op slots 1 and 2 and the checksum slot 3 (CAIScripting.hpp).
 */

/*
 * CAIScripting.cpp - the slots of CAIScripting (vtable 0x5F6F78) that are rebuilt: 1 and 2 (no-ops) and 3 (a checksum of a
 * memory stream). Slot 0 (0x50FEC0) stays original.
 */
#include "s4.h"
#include "game/ai/CAIScripting.hpp"
#include "io/stream/CMemStream.hpp"
#include "util/Adler32.hpp"

using game::ai::CAIScripting;

/* 0x50FFB0 (slot 1): ret 4, no body */
void CC_THISCALL S4R_CAIScripting_Slot1(CAIScripting *, uint32_t)
{
}

/* 0x50FFC0 (slot 2): ret 4, no body */
void CC_THISCALL S4R_CAIScripting_Slot2(CAIScripting *, uint32_t)
{
}

/* 0x50FFD0 (slot 3, ret 4): a CMemStream is made by InitDefault and InitEmpty (0x408100, 0x408170); slot 2 of this
   object is called with the stream (the first pass); InitOwned(true) (0x4081A0) gives the stream its buffer of the
   size the first pass left; slot 2 is called again (the second pass); the Adler-32 of the buffer (0x58A740, bytes,
   length, seed) is returned. The stream is then freed (0x408130, 0x4081E0). The original's SEH frame, which frees the
   stream when an exception passes through, is not reproduced: C++ EH is off in this build. */
uint32_t CAIScripting::Slot3(uint32_t seed)
{
    io::stream::CMemStream stream;
    stream.InitDefault();
    stream.InitEmpty();
    ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 2))(this, &stream);
    stream.InitOwned(true);
    ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 2))(this, &stream);
    const uint32_t checksum = util::Adler32(stream.base, stream.size, seed);
    stream.Dtor();
    return checksum;
}

uint32_t CC_THISCALL S4R_CAIScripting_Slot3(CAIScripting *self, uint32_t seed)
{
    return self->Slot3(seed);
}

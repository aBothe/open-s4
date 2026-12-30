/* UnownedSweep10.cpp - original functions of S4_Main.exe that no class owns (sweep 10); see UnownedSweep10.hpp */
#include "msvc6_vector.h"
#include "game/unowned/UnownedObject578D00.hpp"
#include "game/unowned/UnownedObject57E100.hpp"
#include "game/unowned/UnownedObject589130.hpp"
#include "game/UnownedSweep10.hpp"

namespace game {
namespace unowned {

namespace {

/* 0x5AFEF6 (cdecl, one argument: the block; ret 0; returns eax of its own free call): the game's operator delete wrapper */

/* 0x594270 / 0x5942A0 body (the layout is that of a msvc6 vector): the original calls the free wrapper with the block at + 4, then stores 0 to + 4, + 8 and + 0xC.
   The stored value of eax is the zero of the last xor, so the thunks return 0. */
void ReleaseAndZeroBody(void *object)
{
    msvc6::Vector<uint8_t> *vector = static_cast<msvc6::Vector<uint8_t> *>(object);
    msvc6::OperatorDelete(vector->first);
    vector->first = nullptr;
    vector->last = nullptr;
    vector->end = nullptr;
}

} /* namespace */

/* 0x571500 (no argument; ret 0; returns eax = 0x272). Owner and meaning not known. */
uint32_t CC_CDECL S4R_ReturnsConstant_571500()
{
    return 0x272;
}

/* 0x571930 (no argument; ret 0; returns eax = 0x361). Owner and meaning not known. */
uint32_t CC_CDECL S4R_ReturnsConstant_571930()
{
    return 0x361;
}

/* 0x5719C0 (no argument; ret 0; returns eax = 0x366). Owner and meaning not known. */
uint32_t CC_CDECL S4R_ReturnsConstant_5719C0()
{
    return 0x366;
}

/* 0x578D00 (thiscall; ret 0; returns al = byte at this + 0x4AD). The class of the object is not known. */
uint8_t CC_THISCALL S4R_ByteAt4AD_578D00(void *self)
{
    return static_cast<UnownedObject578D00 *>(self)->byte4AD;
}

/* 0x57CD00 (ret 0; returns al = 1). */
uint8_t CC_CDECL S4R_ReturnsTrue_57CD00()
{
    return 1;
}

/* 0x57CD10 (ret 0; returns al = 1). */
uint8_t CC_CDECL S4R_ReturnsTrue_57CD10()
{
    return 1;
}

/* 0x57E100 (thiscall; ret 0; returns eax = dword at this + 0x10). */
uint32_t CC_THISCALL S4R_DwordAt10_57E100(void *self)
{
    return static_cast<UnownedObject57E100 *>(self)->field10;
}

/* 0x589130 (thiscall; ret 0): eax = (dword at this + 0x2C) -> dword at + 0xC, and 0x20. */
uint32_t CC_THISCALL S4R_FlagThroughPointer_589130(void *self)
{
    return static_cast<UnownedObject589130 *>(self)->target->flags & 0x20;
}

/* 0x5811F0 (two stack arguments; ret 8; returns eax = the first argument). Table entry: (id, function, data, 0) at 0x665784. */
uint32_t CC_STDCALL S4R_ReturnsFirstArgument_5811F0(uint32_t first, uint32_t second)
{
    (void)second;
    return first;
}

/* 0x581200 (two stack arguments; ret 8; returns eax = the second argument). Table entry at 0x6657A4. */
uint32_t CC_STDCALL S4R_ReturnsSecondArgument_581200(uint32_t first, uint32_t second)
{
    (void)first;
    return second;
}

/* 0x59F400 (thiscall; ret 0): frees the block whose pointer is the first dword of this. */
void CC_THISCALL S4R_FreeFirstDword_59F400(void *self)
{
    uint32_t block = *static_cast<uint32_t *>(self);
    msvc6::OperatorDelete(reinterpret_cast<void *>(static_cast<uintptr_t>(block)));
}

/* 0x594270 (thiscall; ret 0; eax is 0 at the ret). */
uint32_t CC_THISCALL S4R_ReleaseAndZero_594270(void *self)
{
    ReleaseAndZeroBody(self);
    return 0;
}

/* 0x5942A0 (thiscall; ret 0; eax is 0 at the ret). The same listing as 0x594270, copied. */
uint32_t CC_THISCALL S4R_ReleaseAndZero_5942A0(void *self)
{
    ReleaseAndZeroBody(self);
    return 0;
}

/* 0x594660 (stdcall, three arguments; ret 0xC). Stores *source into count dwords from destination. The original advances its
   cursor (eax) even when destination is null, and returns it: the cursor starts at destination and ends at destination + 4 * count.
   With count 0 the original returns count (0). */
uint32_t CC_STDCALL S4R_FillDwords_594660(uint32_t *destination, uint32_t count, const uint32_t *source)
{
    if (count == 0)
        return 0;
    uint32_t cursor = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(destination));
    for (uint32_t remaining = count; remaining != 0; --remaining)
    {
        uint32_t value = *source;
        if (cursor != 0)
            *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(cursor)) = value;
        cursor += 4;
    }
    return cursor;
}

} /* namespace unowned */
} /* namespace game */

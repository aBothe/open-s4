/**
 * @file CEcoManager.cpp
 * @brief CEcoManager (namespace game::ecosector): the vtable slots 0, 31 to 35 and 73 to 75 that do not use the object.
 */

/*
 * CEcoManager.cpp - the static members of CEcoManager (CEcoManager.hpp) and their thiscall hook thunks. Slots 71 and 72
 * (0x4FAE00, 0x4FAE20) forward to 0x4B9610 and 0x4B9660 and stay original.
 */
#include "s4.h"
#include "game/ecosector/CEcoManager.hpp"
#include "game/CGameClock.hpp"

using game::ecosector::CEcoManager;

namespace {

/* the word table of slot 74 (stride 4) and the byte table of slot 75 (stride 4, the second byte at +1) */
const uint32_t kWordTable = 0x0066E5C0;
const uint32_t kByteTable = 0x0066E6EC;
/* the dword table of slot 34 (stride 48) */
const uint32_t kLookupTable48 = 0x007D19B4;
/* the dword tables of slots 31 and 35 (stride 848) */
const uint32_t kLookupTable848Slot31 = 0x0068D19C;
const uint32_t kLookupTable848Slot35 = 0x0068D194;

}

/* 0x4F7790 (slot 0): mov eax, 2; ret 4 */
int32_t CEcoManager::Constant2()
{
    return 2;
}

/* 0x4F9140 (slot 34): mov eax, [esp + 4]; push eax; mov ecx, [eax]; call [ecx + 0x80]; then the dword at
   0x7D19B4 + eax * 48 is returned (ret 4). The call passes the vtable pointer (the first dword of the object) as this
   and the object as the one stack argument, as the original does; the callee is not known yet. */
int32_t CEcoManager::Lookup48(const void *object)
{
    void *vptr = *reinterpret_cast<void *const *>(object);
    void *const slot = *reinterpret_cast<void *const *>(static_cast<const uint8_t *>(vptr) + 0x80);
    const uint32_t index = static_cast<uint32_t>(
        reinterpret_cast<int32_t (CC_THISCALL *)(void *, const void *)>(slot)(vptr, object));
    return *reinterpret_cast<const int32_t *>(kLookupTable48 + index * 48u);
}

/* 0x4F9100 (slot 31) and 0x4F9160 (slot 35): mov eax, [esp + 4]; push eax; mov ecx, [eax]; call [ecx + 0x88]; then
   r = eax, index = arg2 + r * 83, and the dword at table + index * 848 is returned (ret 8). As in slot 34, the vtable
   pointer is passed as this and the object as the stack argument. Only the table differs: 0x68D19C for slot 31,
   0x68D194 for slot 35. */
int32_t CEcoManager::Lookup83(const void *object, uint32_t offset, uint32_t table)
{
    void *vptr = *reinterpret_cast<void *const *>(object);
    void *const slot = *reinterpret_cast<void *const *>(static_cast<const uint8_t *>(vptr) + 0x88);
    const uint32_t r = static_cast<uint32_t>(
        reinterpret_cast<int32_t (CC_THISCALL *)(void *, const void *)>(slot)(vptr, object));
    const uint32_t index = offset + r * 83u;
    return *reinterpret_cast<const int32_t *>(table + index * 848u);
}

/* 0x4F77A0 (slot 33): mov eax, [esp + 4]; mov eax, [eax + 4]; ret 4 (the entry's dword at +4; romans1 logs show +4 = 2). The entry is a CEcoManager object, see slot 32. */
int32_t CEcoManager::Field4Of(const uint8_t *entry)
{
    return *reinterpret_cast<const int32_t *>(entry + 4);
}

/* 0x4FBB60 (slot 32): mov eax, [esp + 4]; mov eax, [eax + 8]; ret 4 (the entry's dword at +8). The entry is a CEcoManager object
   (its first dword is the CEcoManager vtable 0x5F5264; romans1 logs show +8 = 2 on every call); the fields at +4 and +8 are not named yet. */
int32_t CEcoManager::Field8Of(const uint8_t *entry)
{
    return *reinterpret_cast<const int32_t *>(entry + 8);
}

/* 0x4FAE40 (slot 73): mov eax, [0xA32A04]; mov eax, [eax + 0x20]; ret 4: the game tick, read through game::CGameClock */
int32_t CEcoManager::Field20OfGlobalObject()
{
    return game::CGameClock::Tick();
}

/* 0x4FAE50 (slot 74): the word at 0x66E5C0 + index * 4 (zero extended), minus one (dec eax); ret 4 */
int32_t CEcoManager::WordTableMinusOne(uint32_t index)
{
    const uint16_t word = *reinterpret_cast<const uint16_t *>(kWordTable + index * 4);
    return static_cast<int32_t>(word) - 1;
}

/* 0x4FAE70 (slot 75): two signed bytes of the table at 0x66E6EC + index * 4, stored as dwords; ret 0xC */
void CEcoManager::ByteTablePair(uint32_t index, int32_t *first, int32_t *second)
{
    const int8_t *entry = reinterpret_cast<const int8_t *>(kByteTable + index * 4);
    *first = static_cast<int32_t>(entry[0]);
    *second = static_cast<int32_t>(entry[1]);
}

/* the thiscall thunks of the rebuilt slots; the object is not used */
int32_t CC_THISCALL S4R_CEcoManager_Slot0(CEcoManager *, uint32_t)
{
    return CEcoManager::Constant2();
}

int32_t CC_THISCALL S4R_CEcoManager_Slot32(CEcoManager *, const uint8_t *entry)
{
    return CEcoManager::Field8Of(entry);
}

int32_t CC_THISCALL S4R_CEcoManager_Slot34(CEcoManager *, const void *object)
{
    return CEcoManager::Lookup48(object);
}

int32_t CC_THISCALL S4R_CEcoManager_Slot31(CEcoManager *, const void *object, uint32_t offset)
{
    return CEcoManager::Lookup83(object, offset, kLookupTable848Slot31);
}

int32_t CC_THISCALL S4R_CEcoManager_Slot35(CEcoManager *, const void *object, uint32_t offset)
{
    return CEcoManager::Lookup83(object, offset, kLookupTable848Slot35);
}

int32_t CC_THISCALL S4R_CEcoManager_Slot33(CEcoManager *, const uint8_t *entry)
{
    return CEcoManager::Field4Of(entry);
}

int32_t CC_THISCALL S4R_CEcoManager_Slot73(CEcoManager *, uint32_t)
{
    return CEcoManager::Field20OfGlobalObject();
}

int32_t CC_THISCALL S4R_CEcoManager_Slot74(CEcoManager *, uint32_t index)
{
    return CEcoManager::WordTableMinusOne(index);
}

void CC_THISCALL S4R_CEcoManager_Slot75(CEcoManager *, uint32_t index, int32_t *first, int32_t *second)
{
    CEcoManager::ByteTablePair(index, first, second);
}

/* game/unnamed/UnownedCalls_SweepK4.cpp - the free functions of UnownedCalls_SweepK4.hpp */
#include "game/states/CGameState.hpp"
#include "game/states/CStateSlideshow.hpp"
#include "game/trade/CInternationalTrader.hpp"
#include "game/simulation/CObjectList.hpp"
#include "msvc6.h"
#include "msvc6_runtime.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CPlayerManager.hpp"
#include "game/unnamed/UnownedCalls_SweepK4.hpp"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "CInputProcessor.hpp"
#include "game/roles/settlers/CPriestRole.hpp"

namespace {

/* 0x441D30 (thiscall, no argument; ret 0) */
using FieldCleanupFn = void(CC_THISCALL *)(void *);
/* 0x4B1BF0 (thiscall, one stack argument; ret 4; returns eax, the entry or 0) */
using KindLookupFn = void *(CC_THISCALL *)(void *table, void *object);
/* 0x4B6D30 (cdecl, two arguments; returns eax) */
using ClampFn = uint32_t(CC_CDECL *)(uint32_t value, uint32_t second);
/* 0x4B73E0 (cdecl, three arguments; returns eax, the second out-pointer) */
using TablePairFn = uint32_t *(CC_CDECL *)(uint32_t index, uint32_t *firstOut, uint32_t *secondOut);

/* 0x794F24: the table of the kind entries, indexed by the high nibble of a kind byte */
void *const *KindEntryTable()
{
    return *reinterpret_cast<void *const **>(reinterpret_cast<uint8_t *>(&::game::trade::CInternationalTrader::Table()) + 4);
}

/* 0x653E60: the GUI surface handle that CStateSlideshow::Surface names for the slides; this function destroys it */
int32_t GuiSurfaceHandle()
{
    return ::game::states::menus::CStateSlideshow::Surface();
}

} /* namespace */

/* 0x4B0F50 (stdcall, three stack arguments; ret 0xC): the object at +0x58 of the first argument is cleaned up by 0x441D30 */
void CC_STDCALL S4R_UnownedCalls_CleanupFieldObject58(void *object, uint32_t unusedSecond, uint32_t unusedThird)
{
    (void)unusedSecond;
    (void)unusedThird;
    if (object != nullptr)
    {
        void *fieldObject = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(object) + 0x58);
        reinterpret_cast<FieldCleanupFn>(&S4R_CTradingBuildingRole_RefreshTradePiles)(fieldObject);
    }
    S4R_NO_TAIL_JUMP();
}

/* 0x4B1150 (stdcall, one stack argument; ret 4; al = 1 when the dword at +4 of the kind's entry is 0x20). The original does not
 * test the entry for null: a null entry faults there as well. */
bool CC_STDCALL S4R_UnownedCalls_KindEntryIsTwentyAt4(void *object)
{
    uint32_t kindIndex = static_cast<uint32_t>(*(reinterpret_cast<uint8_t *>(object) + 0x20)) >> 4;
    void *const *kindTable = KindEntryTable();
    void *entry = reinterpret_cast<KindLookupFn>(reinterpret_cast<void *>(&S4R_NodeLookup4B1BF0))(kindTable[kindIndex], object);
    uint32_t wordAtFour = *(reinterpret_cast<uint32_t *>(entry) + 1);
    bool isTwenty = (wordAtFour == 0x20u);
    S4R_NO_TAIL_JUMP();
    return isTwenty;
}

/* 0x4B72D0 (cdecl, two stack arguments; the eax of 0x4B6D30 is returned) */
uint32_t CC_CDECL S4R_UnownedCalls_ClampedTableValue(uint32_t index, uint32_t second)
{
    uint32_t tableValue = static_cast<uint32_t>(::game::CPlayerManager::Info(static_cast<int>(index)).race);
    uint32_t result = reinterpret_cast<ClampFn>(&S4R_CPriestRole_Threshold)(tableValue, second);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B73A0 (cdecl, three stack arguments). The index is tested as index - 1 against the count, but the table is read at index. */
uint32_t *CC_CDECL S4R_UnownedCalls_TableValuePair(uint32_t index, uint32_t *firstOut, uint32_t *secondOut)
{
    uint32_t selected = 5u;
    uint32_t count = static_cast<uint32_t>(game::CPlayerManager::NumPlayers());
    if (index - 1u < count)
        selected = static_cast<uint32_t>(::game::CPlayerManager::Info(static_cast<int>(index)).race);
    uint32_t *result = reinterpret_cast<TablePairFn>(&S4R_PriestSpellCast_GetConvertGoods)(selected, firstOut, secondOut);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4B7A30 (cdecl, two stack arguments; returns the object or 0) */
void *CC_CDECL S4R_UnownedCalls_FindIndexedObjectWithWord(uint32_t index, uint32_t word)
{
    uint8_t *object = reinterpret_cast<uint8_t *>(reinterpret_cast<void *const *>(game::simulation::CObjectList::Instance().entries)[index]);
    void *result = nullptr;
    if (object != nullptr && object[0xA] == 1 && (*reinterpret_cast<uint32_t *>(object + 0x14) & 0x2000000u) != 0)
    {
        uint32_t objectWord = *reinterpret_cast<uint16_t *>(object + 0xC);
        if (objectWord == word)
            result = object;
    }
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4BC9F0 (cdecl, no arguments; returns the new object or 0). A new base game state (new CGameState). */
void *CC_CDECL S4R_UnownedCalls_NewVptr5D816C(void)
{
    void *block = msvc6::OperatorNew(4u);
    if (block == nullptr)
        return nullptr;
    game::states::CGameState *const state = ::new (block) game::states::CGameState;
    S4R_NO_TAIL_JUMP();
    return state;
}

/* 0x4C52E0 (thiscall, no arguments; ret 0). The listing stores the high byte of the value it received in ecx (the byte at
 * [esp+3] after its own push ecx); ecx is the object, so that byte is the high byte of the object's address. Kept as the listing does it. */
void CC_THISCALL S4R_UnownedCalls_ResetRecordByThisHighByte(void *record)
{
    uint8_t highByteOfRecordAddress = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(record) >> 24);
    uint8_t *bytes = reinterpret_cast<uint8_t *>(record);
    bytes[0] = highByteOfRecordAddress;
    *reinterpret_cast<uint32_t *>(bytes + 4) = 0;
    *reinterpret_cast<uint32_t *>(bytes + 8) = 0;
    *reinterpret_cast<uint32_t *>(bytes + 0xC) = 0;
    S4R_NO_TAIL_JUMP();
}

/* 0x4E1E60 (cdecl, no arguments; returns al, the bool of IGfxEngine::DestroyGuiSurface; the rest of eax is the import's) */
bool CC_CDECL S4R_UnownedCalls_DestroyEngineGuiSurface(void)
{
    bool destroyed = engine::IGfxEngine::Current()->DestroyGuiSurface(GuiSurfaceHandle());
    S4R_NO_TAIL_JUMP();
    return destroyed;
}

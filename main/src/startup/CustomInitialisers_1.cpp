/* startup/CustomInitialisers_1.cpp - the static initializers and atexit destructors of S4_Main.exe that the generator cannot
   write (InitialiserList.inc declares them), first part; see CustomInitialisers_2.cpp. */

#include "game/AlertSlots.hpp"
#include "util/CTrace.hpp"
#include "game/states/campaigns/CStateAOBriefing.hpp"
#include "config/CConfigManager.hpp"
#include "util/SSystemInfo.hpp"
#include "game/LobbyScreenState.hpp"
#include "game/CPlayerManager.hpp"
#include "startup/StaticInitialisers.hpp"
#include "msvc6_ehvec.h"
#include "msvc6_msvcp.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "util/BlockPool.hpp"
#include "game/CPlayerGameData.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/simulation/CDecoObjects.hpp"

namespace {

/* the fields of a std::string the stub writes directly, without _Tidy; the allocator byte has no value */
void ZeroString(msvc6::MsvcString &object)
{
    object.allocator = 0;
    object.ptr = 0;
    object.len = 0;
    object.res = 0;
}

/* a global std::string: the empty allocator, _Tidy(false), then the text */
void AssignGlobalString(msvc6::MsvcString &object, const char *text)
{
    object.InitEmpty();
    object.Assign(text);
}

} // namespace

/* 0x004BCB40 (cdecl, no arguments; ret 0): the map file names of the campaigns, the strings at 0x7B4320 .. 0x7B4370 */
void CC_CDECL Initialise_004BCB40()
{
    ZeroString(game::states::addons::CStateAOBriefing::MapFormat()[0]);
    game::states::addons::CStateAOBriefing::MapFormat()[0].Assign("Map\\Campaign\\ao_roman%01i.map");
    AssignGlobalString(game::states::addons::CStateAOBriefing::MapFormat()[1], "Map\\Campaign\\ao_viking%01i.map");
    AssignGlobalString(game::states::addons::CStateAOBriefing::MapFormat()[2], "Map\\Campaign\\ao_maya%01i.map");
    AssignGlobalString(game::states::addons::CStateAOBriefing::MapFormat()[3], "Map\\Campaign\\ao_settle%01i.map");
    AssignGlobalString(game::states::addons::CStateAOBriefing::MapFormat()[4], "Map\\Campaign\\ao_trojan%02i.map");
    AssignGlobalString(game::states::addons::CStateAOBriefing::MapFormat()[5], "Map\\Campaign\\ao_bonus.map");
}

/* 0x00408640 (cdecl, no arguments; ret 0): the persistence registry tree is destroyed (the original's 0x408650) */
void CC_CDECL Destroy_00408640()
{
    msvc6::TreeDestroy(game::persistence::PersistenceRegistry(), game::persistence::PersistenceRegistryNilSlot(),
                       game::persistence::PersistenceRegistryNilRefs());
}

/* 0x0040DF70 (cdecl, no arguments; ret 0): the deco object pool's chunks are released (the stub's jump 0x40E0F0 reaches util::BlockPool::ReleaseChunks) */
void CC_CDECL Destroy_0040DF70()
{
    S4R_BlockPool_ReleaseChunks(&game::simulation::CDecoObjects::Instance().pool);
}

/* 0x00423E20 (cdecl, no arguments; ret 0): the building lists' pool chunks are released (the stub's jump 0x423E90 reaches util::BlockPool::ReleaseChunks) */
void CC_CDECL Destroy_00423E20()
{
    S4R_BlockPool_ReleaseChunks(&game::buildings::CBuildingLists::Instance().pool);
}

/* 0x0046B5D0 (cdecl, no arguments; ret 0): the ship pool's chunks are released (the stub's jump 0x46B790 reaches util::BlockPool::ReleaseChunks) */
void CC_CDECL Destroy_0046B5D0()
{
    S4R_BlockPool_ReleaseChunks(&util::BlockPool::Instance());
}

namespace
{
/* 0x487EC0 (thiscall; a plain ret): the elements own nothing */
void CC_THISCALL DestroyNothing(void *) {}
}

/* 0x00487EE0 (cdecl, no arguments; ret 0): 15 elements of 16 bytes at 0x7792F8 are destroyed; the element destructor 0x487EC0 is a plain ret */
void CC_CDECL Destroy_00487EE0()
{
    startup::CallStandard(S4R_EhVectorDestructorIterator, &game::AlertSlots::Instance(), 16, 15, DestroyNothing);
}

/* 0x004D18C0 (cdecl, no arguments; ret 0): once per run, 3 std::string elements of 16 bytes at 0x7B7758 are destroyed */
void CC_CDECL Destroy_004D18C0()
{
    if (!startup::FirstDestruction(reinterpret_cast<uintptr_t>(&::game::LobbyScreenState::Instance().stringsDestroyed), 0x01))
        return;
    startup::CallStandard(S4R_EhVectorDestructorIterator, reinterpret_cast<uintptr_t>(&::game::LobbyScreenState::Instance().singleText), 16, 3, msvc6::MsvcString::DestroyElement);
}

/* 0x004E2A40 (cdecl, no arguments; ret 0): once per run, 11 std::string elements of 16 bytes at 0x7B8A28 are destroyed */
void CC_CDECL Destroy_004E2A40()
{
    static uint8_t destroyed = 0; /* 0x7B8A20 */
    if (!startup::FirstDestruction(reinterpret_cast<uintptr_t>(&destroyed), 0x01))
        return;
    startup::CallStandard(S4R_EhVectorDestructorIterator, reinterpret_cast<uintptr_t>(util::SSystemInfo::OsNames()), 16, 11, msvc6::MsvcString::DestroyElement);
}

/* 0x004E8040 (cdecl, no arguments; ret 0): once per run, 9 std::wstring elements of 16 bytes at 0x7B8BA8 are destroyed */
void CC_CDECL Destroy_004E8040()
{
    static uint8_t destroyed = 0; /* bit 0x40 of 0x7B8B73 */
    if (!startup::FirstDestruction(reinterpret_cast<uintptr_t>(&destroyed), 0x40))
        return;
    startup::CallStandard(S4R_EhVectorDestructorIterator, reinterpret_cast<uintptr_t>(config::CConfigManager::AiNames()), 16, 9, msvc6::MsvcWString::DestroyElement);
}

/* 0x004F1010 (cdecl, no arguments; ret 0): once per run, 9 CPlayerGameData elements of 0x90 bytes at 0x7D1B60 are destroyed */
void CC_CDECL Destroy_004F1010()
{
    static uint8_t destroyed = 0; /* bit 0x01 of 0x7D19A8 */
    if (!startup::FirstDestruction(reinterpret_cast<uintptr_t>(&destroyed), 0x01))
        return;
    startup::CallStandard(S4R_EhVectorDestructorIterator, ::game::CPlayerManager::Instance().gameData, 0x90, 9, S4R_CPlayerGameData_FreeSlotList);
}

/* 0x004F6890 (cdecl, no arguments; ret 0): the global log stream at 0x7D2738 is constructed (basic_ofstream, thiscall, with the hidden virtual-base flag 1 of the import; the import pops it) */
void CC_CDECL Initialise_004F6890()
{
    ((void (CC_THISCALL *)(void *, int32_t))s4r_slot_cp_ofstream_ctor)(CTrace::LogStream(), 1);
}

/* 0x004F68B0 (cdecl, no arguments; ret 0): the stream constructed at 0x7D2738 is destroyed through the address 0x7D2790 the listing passes (the basic_ofstream destructor, then the basic_ios one) */
void CC_CDECL Destroy_004F68B0()
{
    ((void (CC_THISCALL *)(void *))s4r_slot_cp_ofstream_dtor)(CTrace::LogStream() + 0x58);
    msvcp_basic_ios_dtor(CTrace::LogStream() + 0x58);
}


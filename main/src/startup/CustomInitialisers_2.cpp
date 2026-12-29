/* startup/CustomInitialisers_2.cpp - the static initializers and atexit destructors of S4_Main.exe that the generator cannot
   write (InitialiserList.inc declares them). Each is the function at its address in the listing, in the order of the table.
   The destructors are not registered here: the table entry calls atexit with them. */
#include "game/simulation/CPileManager.hpp"
#include "game/AlertSlots.hpp"
#include "game/CPlayerManager.hpp"
#include "game/simulation/CSettlers.hpp"
#include "msvc6.h"
#include "msvc6_ehvec.h"
#include "msvc6_string.h"
#include "startup/StaticInitialisers.hpp"
#include "game/persistence/CLoadedObjectMap.hpp"
#include "util/BlockPool.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/savegame/SaveListGlobals.hpp"
#include "game/states/campaigns/CStateAOBriefing.hpp"

/* 0x40BF90: mov ecx, 0x682A08; jmp 0x40BFA0 (the tree of CLoadedObjectMap) */
void CC_CDECL Destroy_0040BF90()
{
    using game::persistence::CLoadedObjectMap;
    msvc6::TreeDestroy(CLoadedObjectMap::Tree(), CLoadedObjectMap::NilSlot(), CLoadedObjectMap::NilRefs());
}

/* 0x41AD10: mov ecx, 0x68CF60; jmp 0x41AD50 -> jmp 0x588870 (the pile pool's ReleaseChunks) */
void CC_CDECL Destroy_0041AD10()
{
    startup::CallThis(S4R_BlockPool_ReleaseChunks, reinterpret_cast<uintptr_t>(game::simulation::CPileManager::Instance()));
}

/* 0x4548F0: mov ecx, 0x72C450; jmp 0x454AE0 -> jmp 0x588870 (the settlers' pool's ReleaseChunks) */
void CC_CDECL Destroy_004548F0()
{
    startup::CallThis(S4R_BlockPool_ReleaseChunks, reinterpret_cast<uintptr_t>(&game::simulation::CSettlers::s_instance));
}

namespace {

/* 0x487EB0 and 0x487EC0: the constructor and the (empty) destructor of an alert slot */
void CC_THISCALL ConstructAlertSlot(void *slot) { *static_cast<uint8_t *>(slot) = 0; }
void CC_THISCALL DestroyAlertSlot(void *) {}

}

/* 0x487E80: mov ecx, 0x7792F8; jmp 0x487E90 (the 15 alert slots, 16 bytes each; the constructor 0x487EB0 clears the first
   byte, the destructor 0x487EC0 does nothing) */
void CC_CDECL Initialise_00487E80()
{
    startup::CallStandard(S4R_EhVectorConstructorIterator, static_cast<void *>(&game::AlertSlots::Instance()), 0x10u, 0xF,
                          &ConstructAlertSlot, &DestroyAlertSlot);
}

/* 0x4BCDA0: the body of CStateAOBriefing::InitSpeechFormats (already rebuilt; the copy of the allocator byte is not kept) */
void CC_CDECL Initialise_004BCDA0()
{
    game::states::addons::CStateAOBriefing::InitSpeechFormats();
}

/* 0x4CABC0: mov ecx, 0x7B65F0; jmp 0x4CABD0 (the save list's globals: saveName zeroed without a release, isNetGame cleared;
   the allocator byte is the top byte of ecx, which is 0 here) */
void CC_CDECL Initialise_004CABC0()
{
    game::states::menus::SaveListGlobals &saves = game::states::menus::SaveListGlobals::Instance();
    saves.saveName.allocator = 0;
    saves.saveName.ptr = 0;
    saves.saveName.len = 0;
    saves.saveName.res = 0;
    saves.isNetGame = 0;
}

/* 0x4F0EF0: destroys the nine CPlayerInfo records at 0x7D19B0 once, guarded by bit 0 of the byte at 0x7D19A9 */
void CC_CDECL Destroy_004F0EF0()
{
    if (!startup::FirstDestruction(0x007D19A9u, 1))
        return;
    startup::CallStandard(S4R_EhVectorDestructorIterator, ::game::CPlayerManager::Instance().players, 0x30u, 9,
                          reinterpret_cast<void (CC_THISCALL *)(void *)>(S4R_CPlayerInfo_Destroy));
}

/* 0x59EBF0 -> 0x59EC00: the three standard streams of the statically linked lex scanner (stdin, stdout, stderr; the
   records at 0xA32ED8, 0x1C bytes each, then the count at 0xA32F40) */
void CC_CDECL Initialise_0059EBF0()
{
    const uint32_t streams = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(IAT_PTR(0x005C16A4u))); /* MSVCRT _iob */
    GAME_VAR(uint32_t, 0x00A32ED8u) = streams;
    GAME_VAR(uint32_t, 0x00A32EDCu) = reinterpret_cast<uintptr_t>("(stdin)");
    GAME_VAR(uint32_t, 0x00A32EE0u) = reinterpret_cast<uintptr_t>("r");
    GAME_VAR(uint32_t, 0x00A32EE4u) = 0xFFFFFF9Du;
    GAME_VAR(uint32_t, 0x00A32EE8u) = reinterpret_cast<uintptr_t>("(internal)");
    GAME_VAR(uint32_t, 0x00A32EECu) = 0;
    GAME_VAR(uint32_t, 0x00A32EF0u) = 1;
    GAME_VAR(uint32_t, 0x00A32EF4u) = 0;
    GAME_VAR(uint32_t, 0x00A32EF8u) = 3;
    GAME_VAR(uint32_t, 0x00A32EFCu) = streams + 0x20u;
    GAME_VAR(uint32_t, 0x00A32F00u) = reinterpret_cast<uintptr_t>("(stdout)");
    GAME_VAR(uint32_t, 0x00A32F04u) = reinterpret_cast<uintptr_t>("w");
    GAME_VAR(uint32_t, 0x00A32F08u) = 0xFFFFFF9Du;
    GAME_VAR(uint32_t, 0x00A32F0Cu) = reinterpret_cast<uintptr_t>("(internal)");
    GAME_VAR(uint32_t, 0x00A32F10u) = 0;
    GAME_VAR(uint32_t, 0x00A32F14u) = 2;
    GAME_VAR(uint32_t, 0x00A32F18u) = 0;
    GAME_VAR(uint32_t, 0x00A32F1Cu) = 3;
    GAME_VAR(uint32_t, 0x00A32F20u) = streams + 0x40u;
    GAME_VAR(uint32_t, 0x00A32F24u) = reinterpret_cast<uintptr_t>("(stderr)");
    GAME_VAR(uint32_t, 0x00A32F28u) = reinterpret_cast<uintptr_t>("w");
    GAME_VAR(uint32_t, 0x00A32F2Cu) = 0xFFFFFF9Du;
    GAME_VAR(uint32_t, 0x00A32F30u) = reinterpret_cast<uintptr_t>("(internal)");
    GAME_VAR(uint32_t, 0x00A32F34u) = 0;
    GAME_VAR(uint32_t, 0x00A32F38u) = 2;
    GAME_VAR(uint32_t, 0x00A32F3Cu) = 0;
    GAME_VAR(uint32_t, 0x00A32F40u) = 3;
}

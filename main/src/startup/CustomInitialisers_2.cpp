/* startup/CustomInitialisers_2.cpp - the static initializers and atexit destructors of S4_Main.exe that the generator cannot
   write (InitialiserList.inc declares them). Each is the function at its address in the listing, in the order of the table.
   The destructors are not registered here: the table entry calls atexit with them. */
#include "game/simulation/CPileManager.hpp"
#include "game/AlertSlots.hpp"
#include "game/CPlayerManager.hpp"
#include "io/OpenFileList.hpp"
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
    static uint8_t destroyed = 0; /* bit 0x01 of 0x7D19A9 */
    if (!startup::FirstDestruction(reinterpret_cast<uintptr_t>(&destroyed), 1))
        return;
    startup::CallStandard(S4R_EhVectorDestructorIterator, ::game::CPlayerManager::Instance().players, 0x30u, 9,
                          reinterpret_cast<void (CC_THISCALL *)(void *)>(S4R_CPlayerInfo_Destroy));
}

/* 0x59EBF0 -> 0x59EC00: the three standard streams of the statically linked lex scanner (stdin, stdout, stderr), the first
   three entries of the open file list (0x24 bytes each; the list's count starts at 3) */
void CC_CDECL Initialise_0059EBF0()
{
    const uintptr_t streams = reinterpret_cast<uintptr_t>(IAT_PTR(0x005C16A4u)); /* MSVCRT _iob, 0x20 bytes per stream */
    io::OpenFileEntry *entries = io::OpenFileList::Table();
    entries[0] = {reinterpret_cast<io::MsvcFile *>(streams), "(stdin)", const_cast<char *>("r"), -99,
                  const_cast<char *>("(internal)"), 0, 1, 0, 3};
    entries[1] = {reinterpret_cast<io::MsvcFile *>(streams + 0x20u), "(stdout)", const_cast<char *>("w"), -99,
                  const_cast<char *>("(internal)"), 0, 2, 0, 3};
    entries[2] = {reinterpret_cast<io::MsvcFile *>(streams + 0x40u), "(stderr)", const_cast<char *>("w"), -99,
                  const_cast<char *>("(internal)"), 0, 2, 0, 3};
}

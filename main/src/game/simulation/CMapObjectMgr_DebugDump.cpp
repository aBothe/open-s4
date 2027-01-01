/* game/simulation/CMapObjectMgr_DebugDump.cpp - the debug switch of the owner dump (0x481E20, plain ret, no arguments). Transcribed
   from the disassembly:
     0x481E20-0x481E26 call BBSupportIsDevelopmentMachine (IAT 0x5C1048, stdcall, no arguments; al = bool);
     0x481E28-0x481E37 development machine: ecx = the object at 0xA32A2C, push 0, call DumpObjectOwners (0x476A90, thiscall,
       ret 4), ret;
     0x481E38-0x481E48 otherwise: ecx = the same object, push 0x80000000, call 0x476CF0 (thiscall, ret 4; the rebuilt stub
       S4R_Stub_00476CF0 is an empty method), ret.
   The name is a guess from what the code does. Checked by reading only; not run in the game. */

#include "msvc6.h"
#include "game/CGameRun.hpp"
#include "BBSupportImports.h"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CMapObjectMgr_DebugDump.hpp"

namespace game::simulation {

void S4R_CMapObjectMgr_DebugDumpOwnersIfDevelopment()
{
    if (BBSupportIsDevelopmentMachine()) {
        CMapObjectMgr::Current()->DumpObjectOwners(0);
        return;
    }
    S4R_Stub_00476CF0(CMapObjectMgr::Current(), 0x80000000u);
}

}  // namespace game::simulation

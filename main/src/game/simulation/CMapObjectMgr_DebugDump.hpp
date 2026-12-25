/* game/simulation/CMapObjectMgr_DebugDump.hpp - the hook entry for 0x481E20 (the debug switch of the owner dump; plain ret, no
   arguments). Implemented in CMapObjectMgr_DebugDump.cpp. */
#ifndef S4R_CMAPOBJECTMGR_DEBUGDUMP_HPP
#define S4R_CMAPOBJECTMGR_DEBUGDUMP_HPP

namespace game::simulation {

/* 0x481E20 (no arguments; plain ret; the name is a guess from what the code does): the debug switch of the owner dump. On a
   development machine (BBSupportIsDevelopmentMachine, IAT 0x5C1048) CMapObjectMgr::DumpObjectOwners(0) runs on the object at
   0xA32A2C; otherwise the empty method 0x476CF0 runs with the argument 0x80000000. */
void S4R_CMapObjectMgr_DebugDumpOwnersIfDevelopment();

}  // namespace game::simulation

#endif

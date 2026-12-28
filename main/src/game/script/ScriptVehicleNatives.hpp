/* game/script/ScriptVehicleNatives.hpp - Lua C functions of the script code about the vehicles and the ferries (ScriptVehicleNatives.cpp):
   cdecl, plain ret; each reads its Lua arguments itself (holder select and LuaCheckArg before each read). */
#ifndef S4R_GAME_SCRIPT_SCRIPTVEHICLENATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTVEHICLENATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x4808A0 (cdecl, plain ret; Lua name "AddVehicle", seven arguments: x, y, player, kind, sub, slot39Argument, notifyAi). The kind 0x406 counts as 5
   for the placement test. When x and y are inside the map, the player is 1 to 8 with a team above 0 and the placement kind (1 to 5)
   is accepted at (x, y) (util::PointAcceptedForKind 0x46C1F0), the vehicle is added with AddToOwnerBucket (0x46BD00, the object
   pool at 0x731EF8) and its id is the result. A positive id gets virtual slot 39 with slot39Argument, and when notifyAi is 1 the AI manager gets
   its event 0x19 (player, id, 1). The number pushed is that id, or 0 when a test fails. */
void CC_CDECL S4R_LuaAddVehicle(void);

/* 0x480AB0 (cdecl, plain ret; Lua name "AddWheelerToFerry", two arguments: the object id and the kind 4 or 0x406): when the id is
   a vehicle that casts to the ferry type, CJobGate::CanAdd(4, 5 for 0x406 else the kind) passes, a vehicle is added to the ferry's
   owner with AddToOwnerBucket and given to CJobGate::Assign on the ferry; pushes nothing */
void CC_CDECL S4R_LuaAddWheelerToFerry(void);

/* 0x480CD0 (cdecl, plain ret; Lua name "AmountInArea", Vehicles library; five arguments: player, kind, x, y, radius). Returns the
   number of vehicles of the player's list of the kind (the list head at 0x732058, index kind + 6 * player) whose position lies
   within HexDistance <= radius of (x, y). Pushes that count as a number; 0 when the player is not 1 to 8 with a team, the kind is
   not 1 to 5, x or y is outside the map or the radius is not 0 to 50. */
void CC_CDECL S4R_LuaVehicleAmountInArea(void);

/* 0x481280 (cdecl, plain ret; Lua name "KillVehicles"; six arguments: player, type, x, y, radius, hideFlag). For the cells within
   HexDistance <= radius of (x, y) (the ring walk NeighbourWalk, end from the table 0x66E5BE at the radius), the object of the cell's
   id is killed (CMapObjectMgr::Kill 0x476070, attacker 0) when it is a vehicle (kind byte 2 or 4) of the player with the type, and its
   flag Bit25 (0x2000000) is set. Its bit 0x100 is cleared first when hideFlag is 0. The player must be 1 to 8 with a team, the type
   1 to 5, x and y inside the map and the radius 0 to 50. Pushes nothing. */
void CC_CDECL S4R_LuaKillVehicles(void);

/* 0x481020 (cdecl, plain ret; Lua name "GetFerryCargoInArea", Vehicles library; four arguments: player, x, y, radius). Pushes six
   numbers: the cargo counter of the ferries (CStdCargoCounter, cleared first) summed over the vehicles of the player's flagged list
   (CFlaggedKindCursor, kind 2; Bit25 or UnderConstruction) within HexDistance <= radius of (x, y); each vehicle adds its cargo through
   its virtual slot 45. The checks (ScriptArgChecks) run after the clear and the pushes come in any case. The last two pushed values
   are the counter's bytes past its end (+0x2C, +0x30), which the original reads from the stack; this port pushes 0 for them. */
void CC_CDECL S4R_LuaGetFerryCargoInArea(void);

}

#endif

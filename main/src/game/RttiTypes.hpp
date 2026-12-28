/* game/RttiTypes.hpp - the RTTI type descriptors of S4_Main.exe that the rebuild passes to the runtime cast (__RTDynamicCast,
   0x5B03B0). The names are guesses from the classes the comments of the callers name; the owners of most descriptors are not
   classes of the rebuild yet, so they are declared here together. The descriptor's address is written once, in its accessor. */
#ifndef S4R_GAME_RTTITYPES_HPP
#define S4R_GAME_RTTITYPES_HPP

#include "msvc6.h"

namespace game {

struct RttiTypes {
    /* 0x626AD8: IEntity (the source of the entity casts) */
    static const void *IEntity() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00626AD8u)); }
    /* 0x626D00: IMovingEntity */
    static const void *IMovingEntity() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00626D00u)); }
    /* 0x626890: CPersistence (the base type of the persistence readers) */
    static const void *CPersistence() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00626890u)); }
    static const void *CSquadLeaderRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629CB0u)); }
    /* 0x62BE80: the info exchange base (guess from CGroupMgr: kTdCInfoExchange) */
    static const void *InfoExchange() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x0062BE80u)); }
    /* 0x62C198: CVehicle */
    static const void *CVehicle() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x0062C198u)); }
    /* 0x627AE0: the role class of the net input processor and the builder's manager source (guess, not named) */
    static const void *RoleSource() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00627AE0u)); }
    /* 0x628898, 0x628900, 0x628928: the role targets of the casts (guess, not named; see the callers) */
    static const void *RoleTarget898() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00628898u)); }
    static const void *RoleTarget900() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00628900u)); }
    static const void *RoleTarget928() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00628928u)); }
    /* 0x629480: ISettlerRole (the source type of the role casts) */
    static const void *ISettlerRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629480u)); }
    /* the settler role classes: the targets of the role loader's casts (CSettlers::LoadRole); names by their RTTI */
    /* 0x626C88: CPlant; 0x6288E8, 0x628770 and 0x628850: building roles (by their RTTI names; the priest spells) */
    static const void *CPlant() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00626C88u)); }
    static const void *CMineRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x006288E8u)); }
    static const void *CMilitaryBuildingRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00628770u)); }
    static const void *CManakopterHallRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00628850u)); }
    static const void *CCarrierRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x006294C0u)); }
    static const void *CDiggerRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629640u)); }
    static const void *CBuilderRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x006294A0u)); }
    static const void *CHouseWorkerRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629CF0u)); }
    static const void *CFreeWorkerRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629760u)); }
    static const void *CSoldierRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629C90u)); }
    static const void *CHunterRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629D48u)); }
    static const void *CPriestRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629FE8u)); }
    static const void *CSaboteurRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x0062A008u)); }
    static const void *CPioneerRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629FC8u)); }
    static const void *CGeologistRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629BA0u)); }
    static const void *CGardenerRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629A28u)); }
    static const void *CDarkGardenerRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x006294E0u)); }
    static const void *CMushroomFarmerRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629F48u)); }
    static const void *CShamanRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x0062BDD0u)); }
    static const void *CSlaveRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x0062BDF0u)); }
    static const void *CFleeRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629738u)); }
    static const void *CThiefRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x0062BDB0u)); }
    static const void *CDonkeyRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629660u)); }
    static const void *CDoorRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629718u)); }
    static const void *CTowerSoldier() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x0062BD90u)); }
    static const void *CHJBRole() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00629CD0u)); }
};

} /* namespace game */

#endif

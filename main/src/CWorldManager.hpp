/* CWorldManager.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The world manager (RTTI name .?AVCWorldManager@@, vtable 0x5C1A54). Its deleting destructor is 0x4015B0. The destructor
 * body (0x4015D0) stores the vtable and runs ReleaseGlobals (0x4018E0), which frees the world's global buffers in a chain of
 * nine pointer releases and releases one object through slot 2 of its vtable with flag 1.
 */
#ifndef S4R_CWORLDMANAGER_HPP
#define S4R_CWORLDMANAGER_HPP

#include "game/map/LandscapeState.hpp"
#include "msvc6.h"

class CWorldManager {
public:
    /* 0x4018E0 (no this, no stack argument; ret): frees the world's global buffers (see CWorldManager.cpp). Static because
     * it touches only globals. */
    static void ReleaseGlobals();

    /* 0x4015D0 (thiscall, no stack argument): stores the vtable 0x5C1A54, then runs ReleaseGlobals. */
    void DtorBody();

    /* 0x4015B0 (vtable slot 0 of 0x5C1A54; thiscall, one stack argument; ret 4): runs DtorBody, then frees the object
     * (operator delete at 0x5AFEF6) when bit 0 of flags is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);

    /* 0x401590 (thiscall, no stack argument; ret): the constructor of the global world manager at 0x681E00. Stores the vtable
     * 0x5C1A54, then zeroes SizeGlobal, WalkTables::CellLimit and the icon layer. */
    void Construct();

    /* the last buffer of the release chain, the global at 0x681E50 (a void pointer): ReleaseGlobals frees it in the chain and
     * the nine 0x4011B0..0x401530 helpers store 0 in their global. The name is a guess; only this class uses it. */
    static void *&ChainTail() { return ::game::map::LandscapeState::Instance().chainTail; }

    /* the guard bytes of the nine exit releases 0x4011D0..0x401550: a bit set means that release already ran. The names are
     * guesses (only the bits are known). */
    static uint8_t &ExitReleaseFlags() { return ::game::map::LandscapeState::Instance().exitReleaseFlags; }
    static uint8_t &ExitReleaseFlagsSecond() { return ::game::map::LandscapeState::Instance().exitReleaseFlagsSecond; }
};

void *CC_THISCALL S4R_CWorldManager_DeletingDestructor(CWorldManager *self, uint8_t flags); /* 0x4015B0 */
void CC_CDECL S4R_CWorldManager_ReleaseGlobals(void);                                   /* 0x4018E0 */
void CC_CDECL S4R_CWorldManager_ZeroGlobal_4011B0(void); /* 0x4011B0: mov [0x681DFC], 0 */
void CC_CDECL S4R_CWorldManager_ZeroGlobal_401220(void); /* 0x401220: mov [0x68299C], 0 */
void CC_CDECL S4R_CWorldManager_ZeroGlobal_401290(void); /* 0x401290: mov [0x6829A0], 0 */
void CC_CDECL S4R_CWorldManager_ZeroGlobal_401300(void); /* 0x401300: mov [0x681CF0], 0 */
void CC_CDECL S4R_CWorldManager_ZeroGlobal_401370(void); /* 0x401370: mov [0x681E08], 0 */
void CC_CDECL S4R_CWorldManager_ZeroGlobal_4013E0(void); /* 0x4013E0: mov [0x6829A4], 0 */
void CC_CDECL S4R_CWorldManager_ZeroGlobal_401450(void); /* 0x401450: mov [0x681E0C], 0 */
void CC_CDECL S4R_CWorldManager_ZeroGlobal_4014C0(void); /* 0x4014C0: mov [0x681E04], 0 */
void CC_CDECL S4R_CWorldManager_ZeroGlobal_401530(void); /* 0x401530: mov [0x681E50], 0 */
CWorldManager *CC_THISCALL S4R_CWorldManager_Construct(CWorldManager *self);                  /* 0x401590 */
void CC_CDECL S4R_CWorldManager_ReleaseAtExit_4011D0(void); /* 0x4011D0: guard bit 1, frees TileIds */
void CC_CDECL S4R_CWorldManager_ReleaseAtExit_401240(void); /* 0x401240: guard bit 2, frees PassWords */
void CC_CDECL S4R_CWorldManager_ReleaseAtExit_4012B0(void); /* 0x4012B0: guard bit 4, frees Cells */
void CC_CDECL S4R_CWorldManager_ReleaseAtExit_401320(void); /* 0x401320: guard bit 8, frees CellFlags */
void CC_CDECL S4R_CWorldManager_ReleaseAtExit_401390(void); /* 0x401390: guard bit 0x10, frees CellWords */
void CC_CDECL S4R_CWorldManager_ReleaseAtExit_401400(void); /* 0x401400: guard bit 0x20, frees ObjectStore */
void CC_CDECL S4R_CWorldManager_ReleaseAtExit_401470(void); /* 0x401470: guard bit 0x40, frees LevelBytes */
void CC_CDECL S4R_CWorldManager_ReleaseAtExit_4014E0(void); /* 0x4014E0: guard bit 0x80, frees StepFlags */
void CC_CDECL S4R_CWorldManager_ReleaseAtExit_401550(void); /* 0x401550: second guard byte bit 1, frees ChainTail */

#endif

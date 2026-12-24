/* CWorldManager.hpp - part of the address map of S4_Main.exe, see s4.h
 *
 * The world manager (RTTI name .?AVCWorldManager@@, vtable 0x5C1A54). Its deleting destructor is 0x4015B0. The destructor
 * body (0x4015D0) stores the vtable and runs ReleaseGlobals (0x4018E0), which frees the world's global buffers in a chain of
 * nine pointer releases and releases one object through slot 2 of its vtable with flag 1.
 */
#ifndef S4R_CWORLDMANAGER_HPP
#define S4R_CWORLDMANAGER_HPP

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

    /* the last buffer of the release chain, the global at 0x681E50 (a void pointer): ReleaseGlobals frees it in the chain and
     * the nine 0x4011B0..0x401530 helpers store 0 in their global. The name is a guess; only this class uses it. */
    static void *&ChainTail() { return GAME_VAR(void *, 0x00681E50); }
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

#endif

/* game/unnamed/UnnamedStaticInitialisers.hpp - four static initialisers of the game whose owner is not known from the sources (the
   .cpp names what they write). Each one is a plain cdecl function without arguments.
     0x481BC0: a jmp to 0x481BD0 (the body); clears the two dwords at 0x7792C8 and 0x7792CC.
     0x4010C0: a jmp to 0x4010D0 (the body); fills the byte table at 0x681CF8 (indexed by the kind, see CTiling.cpp).
     0x48B450: the once-guard of the config object at 0x779818 (flag bit 0x01 of 0x7793E9); the same store as CConfigVar::SetVtableOnly.
     0x4875D0: the flying entity whose id is the first dword of the FlyingEntityBuckets object (0x732BC0) unloads its passengers
               (a tail call of IFlyingEntity::UnloadPassengers, 0x470380). */
#ifndef S4R_GAME_UNNAMED_UNNAMEDSTATICINITIALISERS_HPP
#define S4R_GAME_UNNAMED_UNNAMEDSTATICINITIALISERS_HPP

#include "msvc6.h"

/* 0x481BC0 (cdecl, no arguments, ret 0; returns 0 in eax as the original does) */
int32_t CC_CDECL S4R_ZeroDwordPairAt7792C8();
/* 0x4010C0 (cdecl, no arguments, ret 0; the original leaves al = 1, no caller reads it) */
void CC_CDECL S4R_KindFlagTableAt681CF8_Init();
/* 0x48B450 (cdecl, no arguments, ret 0) */
void CC_CDECL S4R_ConfigVarOnceGuardAt779818();
/* 0x4875D0 (cdecl, no arguments, ret 0) */
void CC_CDECL S4R_UnloadPassengersOfBucketsHead();

#endif

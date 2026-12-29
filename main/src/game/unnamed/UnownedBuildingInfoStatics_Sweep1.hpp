/* game/unnamed/UnownedBuildingInfoStatics_Sweep1.hpp - game functions around the static BuildingInfoOnce object at 0x68CFAC, the
 * byte flag at 0x6E4F74 (cleared by ResetBuildingInfoRows, 0x420970) and the NameValueMapHolder read at 0x423860. The owners are
 * named in the comments only. The hook entries are declared at the bottom. */
#ifndef S4R_GAME_UNNAMED_UNOWNEDBUILDINGINFOSTATICS_SWEEP1_HPP
#define S4R_GAME_UNNAMED_UNOWNEDBUILDINGINFOSTATICS_SWEEP1_HPP

#include "msvc6.h"

/* the once object of the building information loader (the self of 0x420950 and 0x420B10) */
extern uint32_t S4R_BuildingInfoOnceObject;

namespace game::unnamed {

/* 0x420950 (thiscall; ret 0; eax = self): the constructor part of the static BuildingInfoOnce object at 0x68CFAC (its initializer
 * glue jumps here): calls ResetBuildingInfoRows (0x420970) on self, then returns self. */
void *ResetBuildingInfoRowsThenReturnSelf(void *self);

/* 0x420960 (ret 0): the destructor part of BuildingInfoOnce (its atexit glue at 0x4205F0 loads 0x68CFAC and jumps here): clears
 * the once-flag byte at 0x6E4F74. */
void ClearFlagByteAt6E4F74();

/* 0x425D40 (ret 0): calls BuildingInfoOnce::Load (0x420B10) on the static object at 0x68CFAC with the argument false. */
void LoadStaticBuildingInfoOnceWithFalse();

/* 0x423900 (ret 0; one byte; the rest up to 0x423910 is padding): the empty destructor of the static object at 0x68CFAC; the
 * glue at 0x482C40 loads the object into ecx and jumps here. Nothing to do. */
void EmptyStaticBuildingInfoOnceDestructor();

/* 0x423860 (ret 0): returns the map pointer of the NameValueMapHolder singleton, that is the dword at holder + 4 (the holder is
 * returned by its Instance, 0x48FE80). Eax is that pointer. */
void *ReadNameValueMapHolderMapPointer();

} /* namespace game::unnamed */

/* hook entries */
void *CC_THISCALL S4R_ResetBuildingInfoRowsThenReturnSelf_420950(void *self); /* 0x420950 */
void CC_THISCALL S4R_ClearFlagByteAt6E4F74_420960(); /* 0x420960 */
void CC_THISCALL S4R_LoadStaticBuildingInfoOnceWithFalse_425D40(); /* 0x425D40 */
void CC_THISCALL S4R_EmptyStaticBuildingInfoOnceDestructor_423900(); /* 0x423900 */
void *CC_THISCALL S4R_ReadNameValueMapHolderMapPointer_423860(); /* 0x423860 */

#endif

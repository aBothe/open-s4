/* UnownedFunctions_Wave11.hpp - original functions of S4_Main.exe that no class owns (sweep 11). Their owners are not
   known yet, so they are free functions in namespace game::unowned. The naked ones are transcriptions of the listing
   (see UnownedFunctions_Wave11.cpp); the owners are named in the comments of each declaration. */
#ifndef S4R_GAME_UNOWNEDFUNCTIONS_WAVE11_HPP
#define S4R_GAME_UNOWNEDFUNCTIONS_WAVE11_HPP

#include "msvc6.h"

namespace game {
namespace unowned {

/* 0x57CC50 (thiscall, no argument; ret 0): loads this = dword at this + 8, then tail-jumps to 0x5795D0 with it; eax passes through. Owner not known. */
void CC_THISCALL S4R_ClearPointeeField1C_57CC50(void *self);

/* 0x5795D0 (thiscall, no argument; ret 0): dword at this + 0x1C = 0; eax passes through (the caller keeps it). Owner not known. */
void CC_THISCALL S4R_ClearField1C_5795D0(void *self);

/* 0x57D7D0 (thiscall, no argument): this-adjusting thunk, this + 4, tail-jumps to 0x57D810; the target keeps the arguments and eax of the caller. */
void CC_THISCALL S4R_ForwardPlus4_57D7D0(void *self);

/* 0x57D810 (thiscall, no argument; ret 0; exception frame with handler 0x57C010 and scope table 0x57DB00): transcribed from the listing; the frame is the original one (fs:[0] record pushed by the body). */
void CC_THISCALL S4R_ProcessBlocks_57D810(void *self);

/* 0x5943C0 (thiscall, two stack arguments; ret 8): empty method; eax passes through to the caller. */
void CC_THISCALL S4R_NoOpTwoArguments_5943C0(void *self, uint32_t first, uint32_t second);

/* 0x563580 (no argument; ret 0): empty method, one ret; eax passes through to the caller (0x5635FB reads it). Convention not known from the body, declared thiscall as the object is passed in ecx at the call sites. */
void CC_THISCALL S4R_NoOp_563580(void *self);

/* 0x572540 (thiscall, no argument; ret 0): empty method; ecx is the object at global 0xA30E54 at its call from 0x572500; eax passes through. */
void CC_THISCALL S4R_NoOp_572540(void *self);

/* 0x50FE10 (no argument; ret 0): empty handler, one ret; its address is in the name/handler table at 0x5F6EC0 (slot 0x5F6EC4); eax passes through to the dispatcher. */
void CC_CDECL S4R_NoOp_50FE10();

/* 0x5957B0 (thiscall, one stack argument; ret 4; returns al): looks up the key (argument) in the string-keyed map at this + 0x10 (lookup 0x59AB60, MSVCP60 string comparison); returns al = 1 when the found value differs from the dword at this + 0x14. Owner not known. */
uint8_t CC_THISCALL S4R_KeyDiffersFromCount_5957B0(void *self, const void *key);

/* 0x597ED0 (thiscall, two stack arguments; ret 8): calls 0x599D30 on this + 4 with the first argument, then stores the second argument at the pointer it returned. Owner not known. */
void CC_THISCALL S4R_AssignThroughField_597ED0(void *self, const void *key, uint32_t value);

/* 0x599D30 (thiscall, one stack argument; ret 4; returns eax = this + 0x1C): assigns the MsvcString argument into a local, runs 0x496450 on it and returns the address this + 0x1C. Exception frame kept from the listing (handler 0x5C04F8). */
int32_t *CC_THISCALL S4R_StringAssignAt1C_599D30(void *self, const void *source);

/* 0x50F710 (arguments not known; ret 0 when the object is null): if CAIMain::Current() (0x65F01C) is set, tail-jumps to its vtable slot 9 (+0x24) keeping the caller arguments. */
void CC_CDECL S4R_ForwardToAiSlot9_50F710();

/* 0x5951D0 (cdecl, two arguments: the out pointer and the source pointer; ret 0; returns the out pointer): if out is not
   null, copies one dword from the source to it. Owner not known. */
uint32_t *CC_CDECL S4R_CopyDwordWhenOutNotNull_5951D0(uint32_t *out, const uint32_t *source);

} /* namespace unowned */
} /* namespace game */

#endif

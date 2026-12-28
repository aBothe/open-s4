/* game/UnownedFunctions_Sweep2.hpp - game functions with no owning class that could be identified (Sweep 2). The names are
 * neutral: each one is named after what its listing does and its address. Several have no caller in the image; they are
 * checked against the listing only. See UnownedFunctions_Sweep2.cpp. */
#pragma once

#include "msvc6.h"

/* 0x437B90 (cdecl, no arguments; ret 0; returns 0): an empty stub, no caller in the image. */
uint32_t CC_CDECL S4R_Unowned_ReturnZero_437B90();

/* 0x4485D0 (stdcall, two stack arguments; ret 8): an empty body, no caller in the image. */
void CC_STDCALL S4R_Unowned_NoOpTwoArguments_4485D0(uint32_t firstArgument, uint32_t secondArgument);

/* 0x45A460 (stdcall, two stack arguments; ret 8): an empty body, no caller in the image. */
void CC_STDCALL S4R_Unowned_NoOpTwoArguments_45A460(uint32_t firstArgument, uint32_t secondArgument);

/* 0x43CD00 (thiscall, no arguments; ret 0; eax = the word at +0x17C, zero-extended): a getter of an object whose class is not
 * known (the caller at 0x483804 passes the object at +0x58 of an object of kind 0x20 or 0x21). */
uint32_t CC_THISCALL S4R_Unowned_ReadWordAt17C_43CD00(void *object);

/* 0x46C600 (thiscall, no arguments, the ecx is not read; ret 0; eax = the result of the call): calls slot 0 of the object that
 * the global at 0x62C470 points to, with the two arguments 0 and 0 (its ret 8 pops them). The global's class is not known. */
uint32_t CC_THISCALL S4R_Unowned_CallGlobalSlotZeroWithZeros_46C600(void *unusedObject);

/* UnownedFunctions_Sweep3.cpp - bodies of the rebuilt functions of UnownedFunctions_Sweep3.hpp (sweep 3). No class owns them. The
 * original code they replace is in the comment above each thunk; the calls to other originals are made by address. */
#include "msvc6.h"
#include "UnownedFunctions_Sweep3.hpp"

namespace util {

/* the body of 0x474340, 0x48C9B0, 0x48CE00 and 0x496440: *out = *(*(this + 4)) */
inline void CopyWordThroughFieldPointer(void *self, uint32_t *out)
{
    uint32_t *target = *reinterpret_cast<uint32_t **>(static_cast<uint8_t *>(self) + 4);
    *out = *target;
}

} /* namespace util */

/* 0x474340 (thiscall, one stack argument: the out dword; ret 4) */
uint32_t *CC_THISCALL S4R_CopyWordThroughFieldPointer_474340(void *self, uint32_t *out)
{
    util::CopyWordThroughFieldPointer(self, out);
    return out; /* the callers read through eax */
}

/* 0x48C9B0 (thiscall, one stack argument; ret 4) */
uint32_t *CC_THISCALL S4R_CopyWordThroughFieldPointer_48C9B0(void *self, uint32_t *out)
{
    util::CopyWordThroughFieldPointer(self, out);
    return out; /* the callers read through eax */
}

/* 0x48CE00 (thiscall, one stack argument; ret 4) */
uint32_t *CC_THISCALL S4R_CopyWordThroughFieldPointer_48CE00(void *self, uint32_t *out)
{
    util::CopyWordThroughFieldPointer(self, out);
    return out; /* the callers read through eax */
}

/* 0x496440 (thiscall, one stack argument; ret 4) */
uint32_t *CC_THISCALL S4R_CopyWordThroughFieldPointer_496440(void *self, uint32_t *out)
{
    util::CopyWordThroughFieldPointer(self, out);
    return out; /* the callers read through eax */
}

/* 0x475060 (stdcall, four stack arguments; ret 0x10). The original's loop: eax = count - 1, a negative value skips the loop and is the
 * result; else the callee runs count times, eax keeps the callee's result. */
int32_t CC_STDCALL S4R_CallForEachElement_475060(uint8_t *base, uint32_t stride, int32_t count, ElementCalleeFunction callee)
{
    int32_t lastResult = static_cast<int32_t>(static_cast<uint32_t>(count) - 1u);
    if (lastResult >= 0) {
        uint8_t *element = base;
        for (uint32_t remaining = static_cast<uint32_t>(count); remaining != 0; --remaining) {
            lastResult = callee(element);
            element += stride;
        }
    }
    return lastResult;
}

/* 0x47A550 (thiscall, two stack arguments; ret 8): the first dword of the list head is the node; the node's first dword becomes the
 * head; the node is the out value. */
uint32_t *CC_THISCALL S4R_PopFrontListNode_47A550(void *self, uint32_t *outNode, uint32_t unusedArgument)
{
    (void)unusedArgument;
    uint32_t *head = static_cast<uint32_t *>(self);
    uint32_t node = head[0];
    uint32_t *nodeWords = reinterpret_cast<uint32_t *>(node);
    head[0] = nodeWords[0];
    *outNode = node;
    return outNode; /* the caller at 0x47A39E reads through eax */
}

/* 0x487EB0 (thiscall, no arguments; ret 0; returns this in eax) */
void *CC_THISCALL S4R_ClearByteAndReturnSelf_487EB0(void *self)
{
    *static_cast<uint8_t *>(self) = 0;
    return self;
}

/* 0x48E1D0 (thiscall, no arguments; ret 0; returns the dword at this+4 in eax) */
uint32_t CC_THISCALL S4R_ReadDwordAtOffset4_48E1D0(void *self)
{
    return *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + 4);
}

/* 0x48E230 (thiscall, one stack argument; ret 4; returns this in eax) */
void *CC_THISCALL S4R_StoreArgumentAtSelf_48E230(void *self, uint32_t value)
{
    *static_cast<uint32_t *>(self) = value;
    return self;
}

/* 0x48EAB0 (thiscall, one stack argument; ret 4; returns this in eax) */
void *CC_THISCALL S4R_StoreArgumentAtSelf_48EAB0(void *self, uint32_t value)
{
    *static_cast<uint32_t *>(self) = value;
    return self;
}

/* 0x48E650 (cdecl, one stack argument; ret 0) */
uint32_t CC_CDECL S4R_ReturnFirstArgument_48E650(uint32_t value)
{
    return value;
}

/* 0x48E660 (cdecl, one stack argument; ret 0) */
uint32_t CC_CDECL S4R_ReturnFirstArgumentPlus4_48E660(uint32_t value)
{
    return value + 4u;
}

/* 0x48E670 (cdecl, one stack argument; ret 0) */
uint32_t CC_CDECL S4R_ReturnFirstArgumentPlus8_48E670(uint32_t value)
{
    return value + 8u;
}

/* 0x48FBB0 (no arguments; ret 0; returns false in al) */
bool CC_CDECL S4R_ReturnFalse_48FBB0(void)
{
    return false;
}

/* 0x497500 (thiscall, one stack argument; ret 4; returns this in eax). The string release 0x4961E0 is thiscall with no arguments and
 * ret 0; operator delete 0x5AFEF6 is cdecl with one argument. */
void *CC_THISCALL S4R_ReleaseStringAndDeleteIfFlagged_497500(void *self, uint32_t flags)
{
    typedef void (CC_THISCALL *StringReleaseFunction)(void *self);
    typedef void (CC_CDECL *OperatorDeleteFunction)(void *block);
    reinterpret_cast<StringReleaseFunction>(static_cast<uintptr_t>(EXE_ADDRESS(0x004961E0u)))(self);
    if ((flags & 1u) != 0)
        reinterpret_cast<OperatorDeleteFunction>(static_cast<uintptr_t>(EXE_ADDRESS(0x005AFEF6u)))(self);
    return self;
}

/* 0x49A720 (thiscall, one stack argument; ret 4; returns the argument in eax) */
uint32_t CC_THISCALL S4R_StoreArgumentAtOffset8_49A720(void *self, uint32_t value)
{
    *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + 8) = value;
    return value;
}

/* 0x49A950 (thiscall, no arguments; ret 0; returns bool in al): the word at +0xAC is compared with zero (setne) */
bool CC_THISCALL S4R_IsWordAtOffsetACNonZero_49A950(void *self)
{
    return *reinterpret_cast<uint16_t *>(static_cast<uint8_t *>(self) + 0xAC) != 0;
}

/* 0x496400 (thiscall, two stack arguments; ret 8): nothing */
void CC_THISCALL S4R_NoOpTwoArguments_496400(void *self, uint32_t first, uint32_t second)
{
    (void)self;
    (void)first;
    (void)second;
}

/* 0x4A4D80 (thiscall, no arguments; ret 0; the record is the ecx of the call): nothing */
void CC_THISCALL S4R_CFutureEventsExpireKind0_4A4D80(void *record)
{
    (void)record;
}

/* 0x4A2060 (stdcall, two stack arguments; ret 8; xor eax, eax) */
uint32_t CC_STDCALL S4R_CEffectsDirectionStub_4A2060(uint32_t firstWord, uint32_t secondWord)
{
    (void)firstWord;
    (void)secondWord;
    return 0;
}

/* 0x4A2150 (stdcall, one stack argument; ret 4): nothing */
void CC_STDCALL S4R_CEffectsUnfilledKindHandler_4A2150(uint32_t argument)
{
    (void)argument;
}

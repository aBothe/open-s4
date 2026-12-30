/* UnownedFunctions_Wave11.cpp - original functions of S4_Main.exe that no class owns (sweep 11); see
   UnownedFunctions_Wave11.hpp. The naked bodies are the original listing as inline asm: jump targets are local labels, direct
   calls and jumps go through the table of original addresses below, absolute memory operands and IAT calls stay as in the
   listing. */
#include "crt/Msvcrt.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/UnownedFunctions_Wave11.hpp"
#include "msvc6.h"
#include "msvc6_ehvec.h"
#include "UnwindGuard.hpp"
#include "config/CConfigManager.hpp"
#include "game/SortedEntry.hpp"
#include "msvc6_list.h"

/* the std::list<SortedEntry> instances that 0x57D810 uses (0x57DB00, 0x57C010, 0x57DAE0, 0x57DB30, 0x57DB60 and 0x57DC30 in the
   exe): the transcribed code calls them through these pointers */
namespace {

using SortedList = msvc6::List<game::SortedEntry>;
using SortedNode = msvc6::ListNode<game::SortedEntry>;

void CC_THISCALL SortedListConstruct(SortedList *list)
{
    list->InitEmpty(); /* the allocator byte is stored from an uninitialised stack byte in the original */
}

void CC_THISCALL SortedListDestroy(SortedList *list)
{
    for (SortedNode *node = list->head->next; node != list->head; node = node->next)
        ((void (CC_THISCALL *)(game::SortedEntry *, int))node->value.vtable[2])(&node->value, 0);
    list->Destroy();
}

void CC_THISCALL SortedListBegin(SortedList *list, SortedNode **result) { *result = list->head->next; }

void CC_THISCALL SortedListSwap(SortedList *list, SortedList *other) { list->Swap(*other); }

void CC_THISCALL SortedListMerge(SortedList *list, SortedList *other)
{
    list->Merge(*other, [](const game::SortedEntry &a, const game::SortedEntry &b) { return a.sortKey < b.sortKey; });
}

void CC_THISCALL SortedListSplice(SortedList *, SortedNode *where, SortedList *, SortedNode *first, SortedNode *last)
{
    SortedList::Splice(where, first, last);
}

}

/* the callees, by the address of their original */
extern "C" __attribute__((used)) const void *const s4r_w11u_target_5795D0 __asm__("s4r_w11u_target_5795D0") =
    reinterpret_cast<const void *>(&game::unowned::S4R_ClearField1C_5795D0);
extern "C" __attribute__((used)) const void *const s4r_w11u_target_57D810 __asm__("s4r_w11u_target_57D810") =
    reinterpret_cast<const void *>(&game::unowned::S4R_ProcessBlocks_57D810);
extern "C" __attribute__((used)) const void *const s4r_w11u_target_57C010 __asm__("s4r_w11u_target_57C010") =
    reinterpret_cast<const void *>(&SortedListDestroy);
extern "C" __attribute__((used)) const void *const s4r_w11u_target_57DB00 __asm__("s4r_w11u_target_57DB00") =
    reinterpret_cast<const void *>(&SortedListConstruct);
extern "C" __attribute__((used)) const void *const s4r_w11u_target_57DAE0 __asm__("s4r_w11u_target_57DAE0") =
    reinterpret_cast<const void *>(&SortedListBegin);
extern "C" __attribute__((used)) const void *const s4r_w11u_target_57DB30 __asm__("s4r_w11u_target_57DB30") =
    reinterpret_cast<const void *>(&SortedListSwap);
extern "C" __attribute__((used)) const void *const s4r_w11u_target_57DB60 __asm__("s4r_w11u_target_57DB60") =
    reinterpret_cast<const void *>(&SortedListMerge);
extern "C" __attribute__((used)) const void *const s4r_w11u_target_57DC30 __asm__("s4r_w11u_target_57DC30") =
    reinterpret_cast<const void *>(&SortedListSplice);
extern "C" __attribute__((used)) const void *const s4r_w11u_target_5B0286 __asm__("s4r_w11u_target_5B0286") =
    reinterpret_cast<const void *>(&S4R_EhVectorDestructorIterator);
extern "C" __attribute__((used)) const void *const s4r_w11u_target_5B03B6 __asm__("s4r_w11u_target_5B03B6") =
    reinterpret_cast<const void *>(&S4R_EhVectorConstructorIterator);

namespace game {
namespace unowned {

/* 0x57CC50 (thiscall, no argument; ret 0): loads this = dword at this + 8, then tail-jumps to 0x5795D0 with it; eax passes through. Owner not known. */
__attribute__((naked)) void CC_THISCALL S4R_ClearPointeeField1C_57CC50(void *self)
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n"
        "mov ecx, dword ptr [ecx + 8]\n"
        "call dword ptr [s4r_w11u_target_5795D0]\n" /* the original tail-jumps; a call and ret, so checkrets can read the ret */
        "ret\n"
        ".att_syntax\n");
}

/* 0x5795D0 (thiscall, no argument; ret 0): dword at this + 0x1C = 0; eax passes through (the caller keeps it). Owner not known. */
__attribute__((naked)) void CC_THISCALL S4R_ClearField1C_5795D0(void *self)
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n"
        "mov dword ptr [ecx + 0x1c], 0\n"
        "ret\n"
        ".att_syntax\n");
}

/* 0x57D7D0 (thiscall, no argument): this-adjusting thunk, this + 4, tail-jumps to 0x57D810; the target keeps the arguments and eax of the caller. */
__attribute__((naked)) void CC_THISCALL S4R_ForwardPlus4_57D7D0(void *self)
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n"
        "add ecx, 4\n"
        "call dword ptr [s4r_w11u_target_57D810]\n" /* the original tail-jumps; a call and ret, so checkrets can read the ret */
        "ret\n"
        ".att_syntax\n");
}

/* 0x57D810 (thiscall, no argument; ret 0; exception frame with handler 0x57C010 and scope table 0x57DB00): transcribed from the listing; the frame is the original one (fs:[0] record pushed by the body). */
__attribute__((naked)) void CC_THISCALL S4R_ProcessBlocks_57D810(void *self)
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n"
        "push -1\n"
        "mov eax, offset _S4R_SehContinueSearch\n" /* eax is loaded anew below */
        "push eax\n"
        "mov eax, dword ptr fs:[0]\n"
        "push eax\n"
        "mov dword ptr fs:[0], esp\n"
        "sub esp, 0xe8\n"
        "push ebp\n"
        "mov ebp, ecx\n"
        "mov dword ptr [esp + 0x1c], ebp\n"
        "cmp dword ptr [ebp + 8], 2\n"
        "jb L57D810_57DAC7\n"
        "mov al, byte ptr [ebp]\n"
        "push ebx\n"
        "push 0x28\n"
        "mov byte ptr [esp + 0xc], al\n"
        "call _S4R_OperatorNew\n"
        "xor ebx, ebx\n"
        "mov dword ptr [eax], eax\n"
        "mov dword ptr [eax + 4], eax\n"
        "add esp, 4\n"
        "mov dword ptr [esp + 0xc], eax\n"
        "mov dword ptr [esp + 0x10], ebx\n"
        "push dword ptr [s4r_w11u_target_57C010]\n"
        "push dword ptr [s4r_w11u_target_57DB00]\n"
        "push 0x10\n"
        "lea ecx, [esp + 0x3c]\n"
        "push 0xc\n"
        "push ecx\n"
        "mov dword ptr [esp + 0x10c], ebx\n"
        "call dword ptr [s4r_w11u_target_5B03B6]\n"
        "mov eax, dword ptr [ebp + 8]\n"
        "mov byte ptr [esp + 0xf8], 1\n"
        "cmp eax, ebx\n"
        "mov dword ptr [esp + 0x28], ebx\n"
        "je L57D810_57DA97\n"
        "mov eax, dword ptr [esp + 0x10]\n"
        "push esi\n"
        "push edi\n"
        "L57D810_57D899:\n"
        "mov ecx, dword ptr [ebp + 4]\n"
        "mov edx, dword ptr [esp + 0x14]\n"
        "mov ecx, dword ptr [ecx]\n"
        "mov edx, dword ptr [edx]\n"
        "cmp edx, ecx\n"
        "je L57D810_57D8CB\n"
        "mov esi, dword ptr [ecx]\n"
        "cmp edx, esi\n"
        "je L57D810_57D8CB\n"
        "push esi\n"
        "push ecx\n"
        "push ebp\n"
        "push edx\n"
        "lea ecx, [esp + 0x20]\n"
        "call dword ptr [s4r_w11u_target_57DC30]\n"
        "mov eax, dword ptr [esp + 0x18]\n"
        "mov ecx, dword ptr [ebp + 8]\n"
        "inc eax\n"
        "dec ecx\n"
        "mov dword ptr [esp + 0x18], eax\n"
        "mov dword ptr [ebp + 8], ecx\n"
        "L57D810_57D8CB:\n"
        "xor edi, edi\n"
        "test ebx, ebx\n"
        "mov dword ptr [esp + 0x2c], edi\n"
        "jbe L57D810_57DA51\n"
        "lea esi, [esp + 0x3c]\n"
        "L57D810_57D8DD:\n"
        "mov ecx, dword ptr [esi + 4]\n"
        "test ecx, ecx\n"
        "je L57D810_57D9A2\n"
        "lea ecx, [esi - 4]\n"
        "lea edx, [esp + 0x10]\n"
        "cmp edx, ecx\n"
        "je L57D810_57D97A\n"
        "mov ebx, dword ptr [esi]\n"
        "lea eax, [esp + 0x24]\n"
        "push eax\n"
        "lea ecx, [esp + 0x14]\n"
        "mov ebp, dword ptr [ebx]\n"
        "call dword ptr [s4r_w11u_target_57DAE0]\n"
        "mov edi, dword ptr [esp + 0x14]\n"
        "mov eax, dword ptr [esp + 0x24]\n"
        "cmp ebp, ebx\n"
        "mov dword ptr [esp + 0x34], edi\n"
        "je L57D810_57D94C\n"
        "L57D810_57D919:\n"
        "cmp eax, edi\n"
        "je L57D810_57D960\n"
        "mov cl, byte ptr [eax + 0x1c]\n"
        "mov dl, byte ptr [ebp + 0x1c]\n"
        "cmp cl, dl\n"
        "jae L57D810_57D945\n"
        "mov edi, dword ptr [eax]\n"
        "lea edx, [esp + 0x10]\n"
        "push edi\n"
        "push eax\n"
        "push edx\n"
        "push ebp\n"
        "lea ecx, [esi - 4]\n"
        "call dword ptr [s4r_w11u_target_57DC30]\n"
        "mov eax, edi\n"
        "mov edi, dword ptr [esp + 0x34]\n"
        "mov dword ptr [esp + 0x24], eax\n"
        "jmp L57D810_57D948\n"
        "L57D810_57D945:\n"
        "mov ebp, dword ptr [ebp]\n"
        "L57D810_57D948:\n"
        "cmp ebp, ebx\n"
        "jne L57D810_57D919\n"
        "L57D810_57D94C:\n"
        "cmp eax, edi\n"
        "je L57D810_57D960\n"
        "push edi\n"
        "push eax\n"
        "lea eax, [esp + 0x18]\n"
        "lea ecx, [esi - 4]\n"
        "push eax\n"
        "push ebx\n"
        "call dword ptr [s4r_w11u_target_57DC30]\n"
        "L57D810_57D960:\n"
        "mov ecx, dword ptr [esp + 0x18]\n"
        "mov eax, dword ptr [esi + 4]\n"
        "mov ebx, dword ptr [esp + 0x30]\n"
        "mov edi, dword ptr [esp + 0x2c]\n"
        "mov ebp, dword ptr [esp + 0x28]\n"
        "add eax, ecx\n"
        "mov dword ptr [esi + 4], eax\n"
        "xor eax, eax\n"
        "L57D810_57D97A:\n"
        "mov ecx, dword ptr [esi]\n"
        "mov edx, dword ptr [esp + 0x14]\n"
        "mov dword ptr [esi], edx\n"
        "mov dword ptr [esp + 0x14], ecx\n"
        "mov ecx, dword ptr [esi + 4]\n"
        "mov dword ptr [esi + 4], eax\n"
        "inc edi\n"
        "mov eax, ecx\n"
        "add esi, 0xc\n"
        "cmp edi, ebx\n"
        "mov dword ptr [esp + 0x18], eax\n"
        "mov dword ptr [esp + 0x2c], edi\n"
        "jb L57D810_57D8DD\n"
        "L57D810_57D9A2:\n"
        "cmp edi, 0xf\n"
        "jne L57D810_57DA51\n"
        "lea eax, [esp + 0x1c]\n"
        "lea ecx, [esp + 0xec]\n"
        "push eax\n"
        "call dword ptr [s4r_w11u_target_57DAE0]\n"
        "mov edi, dword ptr [esp + 0xf0]\n"
        "lea ecx, [esp + 0x20]\n"
        "push ecx\n"
        "lea ecx, [esp + 0x14]\n"
        "call dword ptr [s4r_w11u_target_57DAE0]\n"
        "mov ecx, dword ptr [esp + 0x1c]\n"
        "mov ebp, dword ptr [esp + 0x14]\n"
        "mov eax, dword ptr [esp + 0x20]\n"
        "cmp ecx, edi\n"
        "je L57D810_57DA19\n"
        "L57D810_57D9E1:\n"
        "cmp eax, ebp\n"
        "je L57D810_57DA31\n"
        "mov dl, byte ptr [eax + 0x1c]\n"
        "cmp dl, byte ptr [ecx + 0x1c]\n"
        "jae L57D810_57DA0F\n"
        "mov esi, dword ptr [eax]\n"
        "push esi\n"
        "push eax\n"
        "lea eax, [esp + 0x18]\n"
        "push eax\n"
        "push ecx\n"
        "lea ecx, [esp + 0xfc]\n"
        "call dword ptr [s4r_w11u_target_57DC30]\n"
        "mov ecx, dword ptr [esp + 0x1c]\n"
        "mov eax, esi\n"
        "mov dword ptr [esp + 0x20], eax\n"
        "jmp L57D810_57DA15\n"
        "L57D810_57DA0F:\n"
        "mov ecx, dword ptr [ecx]\n"
        "mov dword ptr [esp + 0x1c], ecx\n"
        "L57D810_57DA15:\n"
        "cmp ecx, edi\n"
        "jne L57D810_57D9E1\n"
        "L57D810_57DA19:\n"
        "cmp eax, ebp\n"
        "je L57D810_57DA31\n"
        "push ebp\n"
        "lea ecx, [esp + 0x14]\n"
        "push eax\n"
        "push ecx\n"
        "push edi\n"
        "lea ecx, [esp + 0xfc]\n"
        "call dword ptr [s4r_w11u_target_57DC30]\n"
        "L57D810_57DA31:\n"
        "mov edx, dword ptr [esp + 0x18]\n"
        "mov eax, dword ptr [esp + 0xf4]\n"
        "mov ebp, dword ptr [esp + 0x28]\n"
        "add eax, edx\n"
        "mov dword ptr [esp + 0xf4], eax\n"
        "xor eax, eax\n"
        "mov dword ptr [esp + 0x18], eax\n"
        "jmp L57D810_57DA6F\n"
        "L57D810_57DA51:\n"
        "lea ecx, [edi + edi*2]\n"
        "lea eax, [esp + 0x10]\n"
        "push eax\n"
        "lea ecx, [esp + ecx*4 + 0x3c]\n"
        "call dword ptr [s4r_w11u_target_57DB30]\n"
        "cmp edi, ebx\n"
        "jne L57D810_57DA6B\n"
        "inc ebx\n"
        "mov dword ptr [esp + 0x30], ebx\n"
        "L57D810_57DA6B:\n"
        "mov eax, dword ptr [esp + 0x18]\n"
        "L57D810_57DA6F:\n"
        "mov ecx, dword ptr [ebp + 8]\n"
        "test ecx, ecx\n"
        "jne L57D810_57D899\n"
        "test ebx, ebx\n"
        "jbe L57D810_57DA95\n"
        "lea edx, [ebx + ebx*2]\n"
        "mov edi, ebx\n"
        "lea esi, [esp + edx*4 + 0x38]\n"
        "L57D810_57DA87:\n"
        "sub esi, 0xc\n"
        "mov ecx, ebp\n"
        "push esi\n"
        "call dword ptr [s4r_w11u_target_57DB60]\n"
        "dec edi\n"
        "jne L57D810_57DA87\n"
        "L57D810_57DA95:\n"
        "pop edi\n"
        "pop esi\n"
        "L57D810_57DA97:\n"
        "push dword ptr [s4r_w11u_target_57C010]\n"
        "push 0x10\n"
        "lea eax, [esp + 0x38]\n"
        "push 0xc\n"
        "push eax\n"
        "mov byte ptr [esp + 0x108], 0\n"
        "call dword ptr [s4r_w11u_target_5B0286]\n"
        "lea ecx, [esp + 8]\n"
        "mov dword ptr [esp + 0xf8], 0xffffffff\n"
        "call dword ptr [s4r_w11u_target_57C010]\n"
        "pop ebx\n"
        "L57D810_57DAC7:\n"
        "mov ecx, dword ptr [esp + 0xec]\n"
        "pop ebp\n"
        "mov dword ptr fs:[0], ecx\n"
        "add esp, 0xf4\n"
        "ret\n"
        ".att_syntax\n");
}

/* 0x5943C0 (thiscall, two stack arguments; ret 8): empty method; eax passes through to the caller. */
__attribute__((naked)) void CC_THISCALL S4R_NoOpTwoArguments_5943C0(void *self, uint32_t first, uint32_t second)
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n"
        "ret 8\n"
        ".att_syntax\n");
}

/* 0x563580 (no argument; ret 0): empty method, one ret; eax passes through to the caller (0x5635FB reads it). Convention not known from the body, declared thiscall as the object is passed in ecx at the call sites. */
__attribute__((naked)) void CC_THISCALL S4R_NoOp_563580(void *self)
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n"
        "ret\n"
        ".att_syntax\n");
}

/* 0x572540 (thiscall, no argument; ret 0): empty method; ecx is the object at global 0xA30E54 at its call from 0x572500; eax passes through. */
__attribute__((naked)) void CC_THISCALL S4R_NoOp_572540(void *self)
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n"
        "ret\n"
        ".att_syntax\n");
}

/* 0x50FE10 (no argument; ret 0): empty handler, one ret; its address is in the name/handler table at 0x5F6EC0 (slot 0x5F6EC4); eax passes through to the dispatcher. */
__attribute__((naked)) void CC_CDECL S4R_NoOp_50FE10()
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n"
        "ret\n"
        ".att_syntax\n");
}

namespace {

/* the value the string-keyed map holds for the key, inserted as 0 when the key is new (the body of 0x599D30) */
int32_t *SectionValue(msvc6::NameMap::Map &map, const msvc6::MsvcString &key)
{
    msvc6::MsvcString keyCopy;
    keyCopy.allocator = key.allocator;
    keyCopy.ptr = nullptr;
    keyCopy.len = 0;
    keyCopy.res = 0;
    keyCopy.Assign(key);
    msvc6::UnwindGuard release([&keyCopy] { keyCopy.ReleaseShared(); });
    bool inserted;
    return &msvc6::NameMap::Insert(map, {keyCopy, 0}, inserted)->element.value;
}

} /* namespace */

/* 0x5957B0 (thiscall, one stack argument; ret 4; returns al): looks up the key (argument) in the string-keyed map at this + 0x10 (a ConfigSection's key map); returns al = 1 when the map has the key. */
uint8_t CC_THISCALL S4R_KeyDiffersFromCount_5957B0(void *self, const void *key)
{
    config::ConfigSection *const section = static_cast<config::ConfigSection *>(self);
    const bool found = msvc6::SectionKeyMap::Find(section->keys, *static_cast<const msvc6::MsvcString *>(key)) != section->keys.head;
    S4R_NO_TAIL_JUMP();
    return found;
}

/* 0x597ED0 (thiscall, two stack arguments; ret 8): calls 0x599D30 on this + 4 with the first argument, then stores the second argument at the pointer it returned. Owner not known. */
void CC_THISCALL S4R_AssignThroughField_597ED0(void *self, const void *key, uint32_t value)
{
    config::CConfigManager *const manager = static_cast<config::CConfigManager *>(self);
    *SectionValue(manager->sections, *static_cast<const msvc6::MsvcString *>(key)) = static_cast<int32_t>(value);
    S4R_NO_TAIL_JUMP();
}

/* 0x599D30 (thiscall, one stack argument; ret 4; returns eax = this + 0x1C): this is a section map; returns the address of the value it holds for the key, inserted when new. */
int32_t *CC_THISCALL S4R_StringAssignAt1C_599D30(void *self, const void *source)
{
    int32_t *const value = SectionValue(*static_cast<msvc6::NameMap::Map *>(self), *static_cast<const msvc6::MsvcString *>(source));
    S4R_NO_TAIL_JUMP();
    return value;
}

/* 0x50F710 (arguments not known; ret 0 when the object is null): if CAIMain::Current() (0x65F01C) is set, tail-jumps to its vtable slot 9 (+0x24) keeping the caller arguments. */
__attribute__((naked)) void CC_CDECL S4R_ForwardToAiSlot9_50F710()
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n"
        "lea ecx, [_S4R_AIMainStorage]\n"
        "test ecx, ecx\n"
        "je L50F710_50F71F\n"
        "mov eax, dword ptr [ecx]\n"
        "jmp dword ptr [eax + 0x24]\n"
        "L50F710_50F71F:\n"
        "ret\n"
        ".att_syntax\n");
}

/* 0x5951D0 (cdecl, two arguments; ret 0; returns the out pointer): the original keeps eax = out and copies one dword when
   out is not null; the source is read only then. */
uint32_t *CC_CDECL S4R_CopyDwordWhenOutNotNull_5951D0(uint32_t *out, const uint32_t *source)
{
    if (out != nullptr)
    {
        *out = *source;
    }
    return out;
}

} /* namespace unowned */
} /* namespace game */

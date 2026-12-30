/* CConfigManager_Wave11.cpp - BaseLib configuration manager lifetime (sweep 11); see CConfigManager_Wave11.hpp */
#include "config/CConfigManager.hpp"
#include "msvc6/StringMap.hpp"
#include "config/CConfigManager_Wave11.hpp"
#include "msvc6.h"
#include "msvc6/ContainerLock.hpp"

/* the container lock as the assembly below calls it */
extern "C" __attribute__((used)) void __cdecl S4R_ContainerLockEnter() { msvc6::ContainerLock::Enter(); }
extern "C" __attribute__((used)) void __cdecl S4R_ContainerLockLeave() { msvc6::ContainerLock::Leave(); }

/* the callees, at their original addresses */

/* 0x5993B0 (cdecl, no argument; ret 0; exception frame with handler 0x5C048E; returns eax = the new object): BaseLib configuration manager, built by GetConfig (0x5994E0). */
__attribute__((naked)) void *CC_CDECL S4R_CConfigManager_Create_5993B0()
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n"
        "push -1\n"
        "mov eax, offset _S4R_SehContinueSearch\n" /* eax is loaded anew below */
        "push eax\n"
        "mov eax, dword ptr fs:[0]\n"
        "push eax\n"
        "mov dword ptr fs:[0], esp\n"
        "sub esp, 0xc\n"
        "push ebx\n"
        "push esi\n"
        "push 0x20\n"
        "call dword ptr [__imp__s4r_crt_new]\n"
        "mov esi, eax\n"
        "add esp, 4\n"
        "mov dword ptr [esp + 0x10], esi\n"
        "xor ebx, ebx\n"
        "cmp esi, ebx\n"
        "mov dword ptr [esp + 0x1c], ebx\n"
        "je L5993B0_5994C4\n"
        "push ebp\n"
        "push edi\n"
        "mov dword ptr [esi], offset _S4R_CConfigManagerBaseVtable\n"
        "mov al, byte ptr [esp + 0x13]\n"
        "mov cl, byte ptr [esp + 0x13]\n"
        "push 0x24\n"
        "mov byte ptr [esp + 0x28], 1\n"
        "mov byte ptr [esi + 4], al\n"
        "mov byte ptr [esi + 5], cl\n"
        "mov byte ptr [esi + 0xc], bl\n"
        "call dword ptr [__imp__s4r_crt_new]\n"
        "mov edi, eax\n"
        "add esp, 4\n"
        "mov ebp, edi\n"
        "mov dword ptr [edi + 4], ebx\n"
        "mov dword ptr [edi + 0x20], 1\n"
        "call _S4R_ContainerLockEnter\n"
        "cmp dword ptr [_S4R_NameMapNil], ebx\n"
        "jne L5993B0_599443\n"
        "mov dword ptr [_S4R_NameMapNil], edi\n"
        "mov dword ptr [edi], ebx\n"
        "mov edx, dword ptr [_S4R_NameMapNil]\n"
        "xor ebp, ebp\n"
        "mov dword ptr [edx + 8], ebx\n"
        "L5993B0_599443:\n"
        "mov ecx, dword ptr [_S4R_NameMapNilReferences]\n"
        "inc ecx\n"
        "mov dword ptr [_S4R_NameMapNilReferences], ecx\n"
        "call _S4R_ContainerLockLeave\n"
        "cmp ebp, ebx\n"
        "je L5993B0_599467\n"
        "push ebp\n"
        "call dword ptr [__imp__s4r_crt_free]\n"
        "add esp, 4\n"
        "L5993B0_599467:\n"
        "mov edi, dword ptr [_S4R_NameMapNil]\n"
        "push 0x24\n"
        "call dword ptr [__imp__s4r_crt_new]\n"
        "mov dword ptr [eax + 4], edi\n"
        "mov dword ptr [eax + 0x20], ebx\n"
        "mov dword ptr [esi + 8], eax\n"
        "mov dword ptr [esi + 0x10], ebx\n"
        "mov dword ptr [eax], eax\n"
        "mov eax, dword ptr [esi + 8]\n"
        "mov dword ptr [eax + 8], eax\n"
        "mov al, byte ptr [esp + 0x17]\n"
        "push 0xc\n"
        "mov byte ptr [esp + 0x2c], 2\n"
        "mov byte ptr [esi + 0x14], al\n"
        "call dword ptr [__imp__s4r_crt_new]\n"
        "add esp, 8\n"
        "mov dword ptr [eax], eax\n"
        "mov dword ptr [eax + 4], eax\n"
        "mov dword ptr [esi + 0x18], eax\n"
        "mov dword ptr [esi + 0x1c], ebx\n"
        "pop edi\n"
        "mov dword ptr [esi], offset _S4R_CConfigManagerVtable\n"
        "mov eax, esi\n"
        "pop ebp\n"
        "pop esi\n"
        "pop ebx\n"
        "mov ecx, dword ptr [esp + 0xc]\n"
        "mov dword ptr fs:[0], ecx\n"
        "add esp, 0x18\n"
        "ret\n"
        "L5993B0_5994C4:\n"
        "mov ecx, dword ptr [esp + 0x14]\n"
        "pop esi\n"
        "xor eax, eax\n"
        "pop ebx\n"
        "mov dword ptr fs:[0], ecx\n"
        "add esp, 0x18\n"
        "ret\n"
        ".att_syntax\n");
}

/* 0x599610 (cdecl, no argument; ret 0): if CConfigManager::Manager() (0xA32B6C) is set, calls its vtable slot 0 with 1 (deleting), clears the pointer, sets the flag at 0xA32B70. */
void CC_CDECL S4R_CConfigManager_DeleteManager_599610()
{
    [[maybe_unused]] static uint8_t deleted; /* 0xA32B70, only written */
    if (config::CConfigManager *const manager = config::CConfigManager::Manager()) {
        reinterpret_cast<void(CC_THISCALL *)(void *, uint32_t)>(VFUNC(manager, 0))(manager, 1);
        config::CConfigManager::Manager() = nullptr;
    }
    deleted = 1;
}

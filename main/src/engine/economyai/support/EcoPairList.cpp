/*
 * EcoPairList.cpp - the pair search of EconomyAI.dll (see EcoPairList.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/support/EcoPairList.hpp"

namespace engine::economyai {

/* 0x1980D970 (stdcall, ret 8):
 *   mov ecx,[esp+4]; mov eax,[ecx]; test eax,eax; je false; loop: mov esi,[pair]; cmp eax,esi; jne next;
 *   mov eax,[ecx+4]; mov edi,[pair+4]; cmp eax,edi; je true; next: mov eax,[ecx+8]; add ecx,8; test eax,eax; jne loop;
 *   false: xor al,al; ret 8; true: mov al,1; ret 8
 * The walk stops at the first zero key; the value is compared only when the key matches. */
bool EcoPairList::ContainsPair(const Entry *list, const Entry *pair)
{
    for (const Entry *entry = list; entry->key != 0; ++entry) {
        if (entry->key == pair->key && entry->value == pair->value)
            return true;
    }
    return false;
}

/* hook thunk: 0x1980D970 (stdcall, ret 8) */
bool CC_STDCALL S4R_EcoPairList_ContainsPair(const EcoPairList::Entry *list, const EcoPairList::Entry *pair)
{
    bool r = EcoPairList::ContainsPair(list, pair);
    /* not a tail call: a jump at the end would hide this slot's ret 8 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

} /* namespace engine::economyai */

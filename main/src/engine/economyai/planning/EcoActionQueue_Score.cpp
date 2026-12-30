/*
 * EcoActionQueue_Score.cpp - the score of a keyed tree, 0x198019A0 of EconomyAI.dll. The function is naked: its body is the
 * listing, kept as x87 instructions because the value decides what the AI does. ecx = queue; 8(%ebp) node, 12(%ebp) maximize,
 * 16(%ebp) mode; the accumulator is the double at 16(%esp) after the three register pushes. An EcoKeyedListNode has its key
 * node at +0x0C, its stored value (the action id) at +0x10 and its child list at +0x14; slot 1 of the planner's table is
 * called with (action id, key node, maximize, mode).
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoActionQueue.hpp"
#include "engine/economyai/nodes/EcoKeyedListNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"

namespace engine {
namespace economyai {

namespace {

/* EcoNodeList::FindByIndex with a plain name, for the call in inline assembly */
__attribute__((used)) EcoListNode *CC_THISCALL FindChild(const EcoNodeList *list, int32_t index) __asm__("s4r_EcoActionQueue_FindChild");

EcoListNode *CC_THISCALL FindChild(const EcoNodeList *list, int32_t index)
{
    return list->FindByIndex(index);
}

} /* namespace */

static_assert(offsetof(EcoKeyedListNode, keyNode) == 12 && offsetof(EcoKeyedListNode, storedValue) == 16 &&
                  offsetof(EcoKeyedListNode, list) == 20 && offsetof(EcoNodeList, count) == 4,
              "the offsets of the listing");

__attribute__((naked)) double CC_THISCALL S4R_EcoActionQueue_ScoreKeyedNode(EcoActionQueue *self, EcoKeyedListNode *node,
                                                                            int32_t maximize, int32_t mode)
{
    __asm__ __volatile__(
        "pushl %ebp\n\t"
        "movl %esp, %ebp\n\t"
        "andl $-8, %esp\n\t"
        "subl $12, %esp\n\t"
        "pushl %ebx\n\t"
        "pushl %esi\n\t"
        "pushl %edi\n\t"
        "movl 16(%ebp), %edi\n\t"
        "cmpl $1, %edi\n\t"
        "movl %ecx, %esi\n\t"
        "movl $0, 16(%esp)\n\t"
        "movl $0x3ff00000, 20(%esp)\n\t"
        "je 1f\n\t"
        "movl $0, 20(%esp)\n\t"
        "1:\n"
        "movl 8(%ebp), %edx\n\t"
        "movl 20(%edx), %ecx\n\t"
        "movl 4(%ecx), %eax\n\t"
        "testl %eax, %eax\n\t"
        "jne 2f\n\t"
        "movl 12(%ebp), %ecx\n\t"
        "movl (%esi), %eax\n\t"
        "pushl %edi\n\t"
        "pushl %ecx\n\t"
        "movl 12(%edx), %ecx\n\t"
        "movl 16(%edx), %edx\n\t"
        "pushl %ecx\n\t"
        "pushl %edx\n\t"
        "movl %esi, %ecx\n\t"
        "calll *4(%eax)\n\t"
        "popl %edi\n\t"
        "popl %esi\n\t"
        "popl %ebx\n\t"
        "movl %ebp, %esp\n\t"
        "popl %ebp\n\t"
        "retl $12\n\t"
        "2:\n"
        "xorl %ebx, %ebx\n\t"
        "testl %eax, %eax\n\t"
        "jle 5f\n\t"
        "3:\n"
        "pushl %ebx\n\t"
        "calll s4r_EcoActionQueue_FindChild\n\t"
        "cmpl $1, %edi\n\t"
        "jne 4f\n\t"
        "movl 12(%ebp), %ecx\n\t"
        "pushl %edi\n\t"
        "pushl %ecx\n\t"
        "pushl %eax\n\t"
        "movl %esi, %ecx\n\t"
                "calll s4r_EcoActionQueue_ScoreKeyedNode\n\t"
        "fmull 16(%esp)\n\t"
        "jmp 6f\n\t"
        "4:\n"
        "movl 12(%ebp), %edx\n\t"
        "pushl %edi\n\t"
        "pushl %edx\n\t"
        "pushl %eax\n\t"
        "movl %esi, %ecx\n\t"
                "calll s4r_EcoActionQueue_ScoreKeyedNode\n\t"
        "faddl 16(%esp)\n\t"
        "6:\n"
        "movl 8(%ebp), %eax\n\t"
        "incl %ebx\n\t"
        "fstpl 16(%esp)\n\t"
        "movl 20(%eax), %ecx\n\t"
        "cmpl 4(%ecx), %ebx\n\t"
        "jl 3b\n\t"
        "5:\n"
        "movl (%esi), %edx\n\t"
        "cmpl $1, %edi\n\t"
        "jne 7f\n\t"
        "movl 12(%ebp), %eax\n\t"
        "pushl $1\n\t"
        "pushl %eax\n\t"
        "movl 8(%ebp), %eax\n\t"
        "movl 12(%eax), %ecx\n\t"
        "movl 16(%eax), %eax\n\t"
        "pushl %ecx\n\t"
        "pushl %eax\n\t"
        "movl %esi, %ecx\n\t"
        "calll *4(%edx)\n\t"
        "fmull 16(%esp)\n\t"
        "popl %edi\n\t"
        "popl %esi\n\t"
        "popl %ebx\n\t"
        "movl %ebp, %esp\n\t"
        "popl %ebp\n\t"
        "retl $12\n\t"
        "7:\n"
        "movl 12(%ebp), %eax\n\t"
        "pushl %edi\n\t"
        "pushl %eax\n\t"
        "movl 8(%ebp), %eax\n\t"
        "movl 12(%eax), %ecx\n\t"
        "movl 16(%eax), %eax\n\t"
        "pushl %ecx\n\t"
        "pushl %eax\n\t"
        "movl %esi, %ecx\n\t"
        "calll *4(%edx)\n\t"
        "faddl 16(%esp)\n\t"
        "popl %edi\n\t"
        "popl %esi\n\t"
        "popl %ebx\n\t"
        "movl %ebp, %esp\n\t"
        "popl %ebp\n\t"
        "retl $12\n\t");
}

} /* namespace economyai */
} /* namespace engine */

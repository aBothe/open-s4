/* config/CConfigManager_Destruct.cpp - the body of CConfigManager's destructor (0x596270, thiscall, no arguments, plain ret).
 *
 * The original, in order (the frame's unwind actions are not reproduced; nothing in this body is expected to throw):
 *   1. the vtable is VTBL_ConfigManager (0x604EF0);
 *   2. every section of the list (the list at +0x14, its nodes in order) is destroyed (ConfigSection::DestructBody, 0x595610) and
 *      deleted;
 *   3. the list's nodes are erased one by one (0x59A8A0: the node's successor is the out value, the node is freed, the size is
 *      decreased), then the list's head is freed and its head and size are cleared. The original's second loop over the list
 *      (0x59A8E0) only runs while nodes are left; the first loop removes them all, so it is not reproduced;
 *   4. the sections map is erased from its first node to its head (0x59A070, whose nodes' keys are released and nodes freed), its head
 *      freed, and its head and size cleared;
 *   5. the shared nil node of the sections map (0x779884, count 0x779880) is released under _Lockit;
 *   6. the vtable is the base part of the manager (VTBL_ConfigManagerBase, 0x604EAC).
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_list.h"
#include "config/CConfigManager.hpp"
#include "config/ConfigSection.hpp"

using config::CConfigManager;
using config::ConfigSection;
using msvc6::ListNode;

namespace {

/* 0x59A8A0 (thiscall: ecx = the list; stack: the out successor, then the node; ret 8): removes the node from the list, frees it,
 * decreases the size, and stores the node's successor in out */
void EraseListNode(msvc6::List<uint32_t> *list, ListNode<uint32_t> **out, ListNode<uint32_t> *node)
{
    ((void (CC_THISCALL *)(void *, ListNode<uint32_t> **, ListNode<uint32_t> *))0x0059A8A0u)(list, out, node);
}

} /* namespace */

/* 0x596270 (thiscall, no arguments; plain ret): the body of the manager's destructor (see the file header) */
void CConfigManager::DestructBody()
{
    vtable = Vtable();

    /* 2. the sections, in list order: each is destroyed and deleted */
    ListNode<uint32_t> *const listHead = list.head;
    for (ListNode<uint32_t> *node = listHead->next; node != listHead; node = node->next) {
        ConfigSection *section = reinterpret_cast<ConfigSection *>(static_cast<uintptr_t>(node->value));
        if (section != nullptr) {
            section->DestructBody();
            msvc6::OperatorDelete(section);
        }
    }

    /* 3. the list nodes are erased from the first; the successor is read before the node is freed */
    while (list.head->next != list.head) {
        ListNode<uint32_t> *node = list.head->next;
        ListNode<uint32_t> *successor = nullptr;
        EraseListNode(&list, &successor, node);
    }
    msvc6::OperatorDelete(list.head);
    list.head = nullptr;
    list.size = 0;

    /* 4. and 5. the sections map is erased, its head freed and its reference to the shared nil node released */
    msvc6::NameMap::Destroy(sections);

    /* 6. the base part of the manager is what remains */
    vtable = BaseVtable();
}

/* hook thunk (thiscall, no arguments, plain ret) */
void CC_THISCALL S4R_CConfigManager_DestructBody(CConfigManager *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

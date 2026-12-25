/* config/ConfigSectionLookup.cpp - the section list of CConfigManager (BaseLib): FindSection (0x598180) and the key count of a
 * section (virtual slot 10, 0x598E50). The section objects are ConfigSection (ConfigSection.hpp).
 *
 * The list is the manager's std::list at +0x14 (msvc6::List<uint32_t>: a node is next, prev, value; the value is the section
 * pointer). The string operator== is MSVCP60 (msvc6_msvcp.h). The constructor of a section is called by its address (0x595370). */
#include "s4.h"
#include "msvc6_crt.h"
#include "msvc6_string.h"
#include "msvc6_list.h"
#include "util/GameHeap.hpp"
#include "UnwindGuard.hpp"
#include "config/CConfigManager.hpp"
#include "config/ConfigSection.hpp"
#include "config/ConfigSectionLookup.hpp"

using config::CConfigManager;
using config::ConfigSection;
using msvc6::ListNode;
using msvc6::MsvcString;

/* 0x598180: the sections are searched in list order; a section matches when its name (the string at +0x00) equals the name.
 * When none matches and create is set, a new section is built (0x20 bytes, constructor 0x595370 with the name), appended at the
 * end of the list (std::list push_back: a 0xC-byte node whose value is the section), and the list size is increased. */
ConfigSection *CConfigManager::FindSection(const MsvcString *name, bool create)
{
    ListNode<uint32_t> *const sentinel = list.head;
    for (ListNode<uint32_t> *node = sentinel->next; node != sentinel; node = node->next) {
        ConfigSection *section = reinterpret_cast<ConfigSection *>(static_cast<uintptr_t>(node->value));
        if (MSVCP60_EqStr(name, &section->name))
            return section;
    }
    if (!create)
        return nullptr;

    /* new ConfigSection(name): the object is 0x20 bytes; the constructor returns it (eax), or 0 when there is no object */
    ConfigSection *section = nullptr;
    ConfigSection *storage = util::NewBytes<ConfigSection>(0x20);
    if (storage != nullptr)
        section = ((ConfigSection * (CC_THISCALL *)(ConfigSection *, const MsvcString *))0x00595370)(storage, name);

    /* the list node: the sentinel's previous node is linked in front of the sentinel */
    ListNode<uint32_t> *node = util::Alloc<ListNode<uint32_t>>();
    node->next = sentinel;
    node->prev = sentinel->prev;
    sentinel->prev = node;
    node->prev->next = node;
    node->value = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(section));
    ++list.size;
    return section;
}

/* 0x598E50 (virtual slot 10): a temporary std::string of the name, the section found or created (FindSection with create set);
 * the temporary is released through its reference count (ReleaseShared, the release the original inlines). The key count is
 * the section's +0x1C, 0 when there is no section. */
int32_t CConfigManager::SectionKeyCount(const char *sec)
{
    ConfigSection *section = nullptr;
    {
        MsvcString name;
        name.InitEmpty();
        msvc6::UnwindGuard release([&name] { name.ReleaseShared(); });
        name.Assign(sec, static_cast<unsigned>(strlen(sec)));
        section = FindSection(&name, true);
    }
    return section != nullptr ? static_cast<int32_t>(section->keys.size) : 0;
}

ConfigSection *CC_THISCALL S4R_CConfigManager_FindSection(CConfigManager *self, const MsvcString *name, bool create)
{
    ConfigSection *found = self->FindSection(name, create);
    S4R_NO_TAIL_JUMP();
    return found;
}

int32_t CC_THISCALL S4R_CConfigManager_SectionKeyCount(CConfigManager *self, const char *sec)
{
    const int32_t count = self->SectionKeyCount(sec);
    S4R_NO_TAIL_JUMP();
    return count;
}

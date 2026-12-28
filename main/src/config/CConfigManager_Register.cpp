/* config/CConfigManager_Register.cpp - the registration and the save of CConfigManager (BaseLib configuration manager):
 * RegisterTable (0x598020, virtual slot 7), Register (0x5990C0, slot 12) and Save (0x598D60, slot 9).
 *
 * RegisterTable: for each row {value, name} of the table (a count of rows; nothing for a null table or a count <= 0), the name is
 *   copied into a key pair (the pair's value is 0) that the map insert 0x496450 takes (the sections map at this+4; the result is
 *   pair<iterator, bool>). The node's value is then set to the row's value, also when the key existed.
 * Register: the section is found or created (FindSection, create = true); when it exists, the key is set to the variable when the
 *   key has none yet (ConfigSection::SetVariableIfMissing).
 * Save: the section is found or created the same way; without one the result is false, otherwise ConfigSection::Write(path) is the result.
 * The temporary strings are released as the original does (a refcount release, or a free after the insert); a throw releases them too.
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "msvc6/MsvcPairIterBool.hpp"
#include "config/CConfigManager.hpp"
#include "config/ConfigKeyValue.hpp"
#include "config/ConfigSection.hpp"
#include "config/ConfigTableEntry.hpp"

using config::CConfigManager;
using config::ConfigKeyValue;
using config::ConfigSection;
using config::ConfigTableEntry;
using msvc6::MsvcPairIterBool;
using msvc6::MsvcString;
using ValueNode = config::CConfigManager::ValueNode;

namespace {

/* 0x496450 (thiscall on the sections map; stack: the result pair<iterator, bool>, then the key pair (const pair *); ret 8): the
 * insert-or-find of the key. The key pair is copied by the map when the key is new. */
void InsertSectionKey(CConfigManager *manager, MsvcPairIterBool *result, const ConfigKeyValue *keyValue)
{
    ((void (CC_THISCALL *)(void *, MsvcPairIterBool *, const ConfigKeyValue *))EXE_ADDRESS(0x00496450))(&manager->sections, result, keyValue);
}

} /* namespace */

/* 0x598020 (virtual slot 7; thiscall, two stack arguments: the table (const ConfigTableEntry *) and its count; ret 8) */
void CConfigManager::RegisterTableEntries(const ConfigTableEntry *table, int32_t count)
{
    if (table == nullptr || count <= 0)
        return;

    const ConfigTableEntry *row = table;
    for (int32_t remaining = count; remaining > 0; --remaining, ++row) {
        MsvcString name;
        name.Init(row->name);
        msvc6::UnwindGuard releaseName([&name] { name.ReleaseShared(); });

        ConfigKeyValue keyValue;
        keyValue.key.InitEmpty();
        keyValue.key.Assign(name);
        keyValue.value = 0;
        msvc6::UnwindGuard releaseKey([&keyValue] { keyValue.key.ReleaseShared(); });

        MsvcPairIterBool inserted;
        InsertSectionKey(this, &inserted, &keyValue);
        /* the key pair's string is freed on the normal path (Tidy with keep = false), released by the guard only on a throw */
        releaseKey.Dismiss();
        keyValue.key.Free();

        ValueNode *node = reinterpret_cast<ValueNode *>(static_cast<uintptr_t>(inserted.first));
        node->value = row->value;
        /* releaseName runs here: the name is released after the node is set */
    }
}

/* 0x5990C0 (virtual slot 12; thiscall, three stack arguments: the section, the key and the variable; ret 0xC) */
void CConfigManager::RegisterVariable(const char *sec, const char *key, config::CConfigVar *variable)
{
    ConfigSection *section = nullptr;
    {
        MsvcString name;
        name.Init(sec);
        msvc6::UnwindGuard releaseName([&name] { name.ReleaseShared(); });
        section = FindSection(&name, true);
    }
    if (section == nullptr)
        return;

    MsvcString keyText;
    keyText.Init(key);
    msvc6::UnwindGuard releaseKey([&keyText] { keyText.ReleaseShared(); });
    section->SetVariableIfMissing(&keyText, variable);
}

/* 0x598D60 (virtual slot 9; thiscall, two stack arguments: the section and the path; ret 8; bool in al) */
bool CConfigManager::SaveSection(const char *sec, const char *path)
{
    ConfigSection *section = nullptr;
    {
        MsvcString name;
        name.Init(sec);
        msvc6::UnwindGuard releaseName([&name] { name.ReleaseShared(); });
        section = FindSection(&name, true);
    }
    if (section == nullptr)
        return false;
    return section->Write(path);
}

/* hook thunks (the stack arguments of each slot) */
void CC_THISCALL S4R_CConfigManager_RegisterTable(CConfigManager *self, const ConfigTableEntry *table, int32_t count)
{
    self->RegisterTableEntries(table, count);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CConfigManager_Register(CConfigManager *self, const char *sec, const char *key, config::CConfigVar *variable)
{
    self->RegisterVariable(sec, key, variable);
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CConfigManager_Save(CConfigManager *self, const char *sec, const char *path)
{
    const bool saved = self->SaveSection(sec, path);
    S4R_NO_TAIL_JUMP();
    return saved;
}

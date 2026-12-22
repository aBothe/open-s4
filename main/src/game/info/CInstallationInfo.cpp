/**
 * @file CInstallationInfo.cpp
 * @brief CInstallationInfo (namespace game::info)
 * @details
 *   CInstallationInfo (CInstallationInfo.hpp), the installation check object (vtable 0x5DBCA0, global at 0x7B89EC): the constructor (0x4E1990), slot 0 LoadStartupConfigs (0x4E1350), slot 1 RunStartResources (0x4E13D0), slot 2 LoadStartupGfx (0x4E1390), and their helpers LoadConfigFile (0x4E11F0) and LoadGfxIndex (0x4E1250). Slot 3 CheckInstallation (0x4E1920) is rebuilt at the end of this file; its callee 0x4E19A0 and the file routine 0x4E0F60 are original. Checked: the build and checkrets only; not run in game.
 */

/* game/info/CInstallationInfo.cpp - CInstallationInfo: the constructor (0x4E1990) and the start-up loads (slots 0 to 2,
   0x4E1350, 0x4E13D0, 0x4E1390) with their helpers (0x4E11F0, 0x4E1250). The file routine 0x4E0F60 stays original. */
#include "s4.h"
#include "game/InstallationCheck.hpp"
#include "game/info/CInstallationInfo.hpp"
#include "game/SConfigFileEntry.hpp"
#include "game/SGfxFileEntry.hpp"

/* the file routine of the original (cdecl, the path and the flags; returns the accumulated result): not rebuilt */
#define FUN_004E0F60_FileRoutine  ((uint32_t (CC_CDECL *)(const char *, uint32_t))0x004E0F60)
/* the start-up tables (the same tables as the installation check: InstallationCheck.cpp) */
#define CONFIG_STARTUP_TABLE      ((const ::SConfigFileEntry *)0x005DB980)  /* ends at a null name */
#define GFX_STARTUP_TABLE         ((const ::SGfxFileEntry *)0x005DBA40)     /* ends at a negative index */

namespace game::info {

/* 0x4E1990: mov [0x7B89EC], 0x5DBCA0; ret */
void CInstallationInfo::Construct() {
    vtable = VTBL_CInstallationInfo;
}

/* 0x4E1350 (slot 0): the config table; the byte at +4 of an entry (the struct's pad) selects it */
void CInstallationInfo::LoadStartupConfigs() {
    for (const ::SConfigFileEntry *entry = CONFIG_STARTUP_TABLE; entry->name != nullptr; entry++) {
        if (static_cast<uint8_t>(entry->pad) != 0)
            LoadConfigFile(entry->name, 1);
    }
}

/* 0x4E13D0 (slot 1): the start resources script, through the file routine with flag 1 */
void CInstallationInfo::RunStartResources() {
    FUN_004E0F60_FileRoutine("Script\\Internal\\StartResources.txt", 1);
}

/* 0x4E1390 (slot 2): the graphics table; the loop ends at the first negative index */
void CInstallationInfo::LoadStartupGfx() {
    for (const ::SGfxFileEntry *entry = GFX_STARTUP_TABLE; entry->index >= 0; entry++) {
        if (static_cast<uint8_t>(entry->pad) != 0)
            LoadGfxIndex(entry->index, 1);
    }
}

/* 0x4E11F0 */
uint32_t CInstallationInfo::LoadConfigFile(const char *name, uint32_t flags) {
    if (name == nullptr || name[0] == '\0')
        return flags;
    char file[0x200];
    crt_snprintf(file, 0x1FF, "Config\\%s.cfg", name);
    file[0x1FF] = '\0';
    return FUN_004E0F60_FileRoutine(file, flags);
}

/* 0x4E1250: the six extensions in the original's order; each file's result is the next file's flags */
uint32_t CInstallationInfo::LoadGfxIndex(int index, uint32_t flags) {
    static const char *const kExtensions[6] = {"dil", "gil", "jil", "pi2", "pi4", "sil"};
    uint32_t acc = flags;
    for (int i = 0; i < 6; i++) {
        char file[0x200];
        crt_snprintf(file, 0x1FF, "Gfx\\%i.%s", index, kExtensions[i]);
        file[0x1FF] = '\0';
        acc = FUN_004E0F60_FileRoutine(file, acc);
    }
    return acc;
}

/* 0x4E1920 (slot 3; thiscall, one stack argument; ret 4). Listing order: the trace "Checking installation..." (level 1,
 * cdecl); the config table check (0x4E1580, flags), its result AND 1; the graphics table check (0x4E15C0, flags), AND;
 * the script check (0x4E1600, flags), AND; the trace "Installation check: %s!" with "OK" when the result is nonzero, else
 * "Failed" (level 1, cdecl); then the Gfx\34 check 0x4E19A0 (original, thiscall, no argument, ret 0) on this. Returns the result. */
bool CInstallationInfo::CheckInstallation(int flags)
{
    BBSupportTracePrintF(1, "Checking installation...");
    uint8_t ok = static_cast<uint8_t>(S4R_CheckConfigFiles(flags)) & 1;
    ok &= static_cast<uint8_t>(S4R_CheckGfxFiles(flags));
    ok &= static_cast<uint8_t>(S4R_CheckInstallationScript(flags));
    BBSupportTracePrintF(1, "Installation check: %s!", ok != 0 ? (const char *)0x00653DE4 : (const char *)0x00653DDC);
    /* 0x4E19A0: the Gfx\34 check (original; thiscall, no argument, ret 0; the object is passed in ecx as the listing does) */
    ((void (CC_THISCALL *)(void *))0x004E19A0)(this);
    return ok != 0;
}

} /* namespace game::info */

/* 0x4E1990: the constructor is entered from the CRT static initializers without an object (its stub stores the vtable at
   the fixed address 0x7B89EC, the object's own address), so the hook takes no this. */
void S4R_CInstallationInfo_Construct(void) {
    game::info::CInstallationInfo::Instance().Construct();
}

/* 0x4E1350 (slot 0) */
void CC_THISCALL S4R_CInstallationInfo_LoadStartupConfigs(game::info::CInstallationInfo *self) {
    self->LoadStartupConfigs();
}

/* 0x4E13D0 (slot 1) */
void CC_THISCALL S4R_CInstallationInfo_RunStartResources(game::info::CInstallationInfo *self) {
    self->RunStartResources();
}

/* 0x4E1390 (slot 2) */
void CC_THISCALL S4R_CInstallationInfo_LoadStartupGfx(game::info::CInstallationInfo *self) {
    self->LoadStartupGfx();
}

/* 0x4E11F0 */
uint32_t CC_CDECL S4R_CInstallationInfo_LoadConfigFile(const char *name, uint32_t flags) {
    return game::info::CInstallationInfo::LoadConfigFile(name, flags);
}

/* 0x4E1250 */
uint32_t CC_CDECL S4R_CInstallationInfo_LoadGfxIndex(int index, uint32_t flags) {
    return game::info::CInstallationInfo::LoadGfxIndex(index, flags);
}

/* 0x4E1920 (slot 3; thiscall, one stack argument; ret 4): the installation check. */
bool CC_THISCALL S4R_CInstallationInfo_CheckInstallation(game::info::CInstallationInfo *self, int flags)
{
    bool r = self->CheckInstallation(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

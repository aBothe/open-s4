/* game/info/CInstallationInfo.hpp - CInstallationInfo (RTTI, vtable 0x5DBCA0): the installation check and the start-up file
   loads. The one object is the global at 0x7B89EC (its constructor, 0x4E1990, stores the vtable, reached through a static
   initializer at 0x4E1980); the object has no data of its own.

   Vtable: slot 0 LoadStartupConfigs (0x4E1350), slot 1 RunStartResources (0x4E13D0), slot 2 LoadStartupGfx (0x4E1390),
   slot 3 CheckInstallation (0x4E1920, ret 4, rebuilt). The dword after slot 3 (0x5DBCAC+4) is 1, not code, and the RTTI
   object locator of the vtable is at 0x5DBC9C.

   What is rebuilt here: the slots 0 to 3, the two helpers the slots 0 to 2 call, LoadConfigFile (0x4E11F0) and LoadGfxIndex
   (0x4E1250), and the file routine they call, FileRoutine (0x4E0F60: a file read whose Adler-32 is the flag accumulator).
   The installation check (CheckInstallation, 0x4E1920) is rebuilt, with its callee the Gfx\34 check (CheckGfx34, 0x4E19A0),
   and the table checks it calls are the free functions of game/InstallationCheck.hpp (rebuilt). Namespace game::info. */
#ifndef S4R_CINSTALLATIONINFO_HPP
#define S4R_CINSTALLATIONINFO_HPP

#include "msvc6.h"
#include "WrapperTrace.hpp"

namespace game::info {

#define VTBL_CInstallationInfo  ((const void *)0x005DBCA0u)

class CInstallationInfo {
public:
    const void *vtable;   /* +0x00: VTBL_CInstallationInfo (the constructor stores it); the object has no other data */

    /* The one object, at its fixed address (0x7B89EC). */
    static CInstallationInfo &Instance() { alignas(4) static uint8_t storage[4]{}; return reinterpret_cast<CInstallationInfo &>(storage); }

    /* 0x4E1990 (thiscall, ret 0): the constructor; stores the vtable. */
    void Construct();

    /* slot 0, 0x4E1350 (thiscall, ret 0): for each entry of the config table at 0x5DB980 (ends at a null name) whose byte
       at +4 is set, LoadConfigFile(name, checksum); the checksum starts at 1 and is returned. */
    __attribute__((noinline)) uint32_t LoadStartupConfigs();

    /* slot 1, 0x4E13D0 (thiscall, ret 0): the file routine (0x4E0F60) on Script\Internal\StartResources.txt with flag 1; returns it. */
    __attribute__((noinline)) uint32_t RunStartResources();

    /* slot 2, 0x4E1390 (thiscall, ret 0): for each entry of the graphics table at 0x5DBA40 (ends at a negative index) whose
       byte at +4 is set, LoadGfxIndex(index, checksum); the checksum starts at 1 and is returned. */
    __attribute__((noinline)) uint32_t LoadStartupGfx();

    /* 0x4E11F0 (cdecl, name and flags; ret 0): an empty or null name returns flags; otherwise the file routine on
       "Config\<name>.cfg" with flags. */
    static uint32_t LoadConfigFile(const char *name, uint32_t flags);

    /* 0x4E1250 (cdecl, index and flags; ret 0): the file routine on Gfx\<index>.<ext> for the extensions dil, gil, jil, pi2,
       pi4 and sil in that order, each call taking the result of the one before as its flags; returns the last result. */
    static uint32_t LoadGfxIndex(int index, uint32_t flags);

    /* 0x4E0F60 (cdecl, the path and the flags; ret 0): an empty or null name returns flags. Otherwise the file is opened
       (CFileEx, mode 6), read whole, and the result is the Adler-32 of its bytes seeded with flags. A BaseLib file exception
       while opening or reading keeps the flags (the buffer is then not freed, as the original does). */
    static uint32_t FileRoutine(const char *name, uint32_t flags);

    /* One entry of the Gfx\34 table at 0x5DBB48 (0x14 bytes): the file offset of the word pair the check reads, the two
       words the last pass writes (newA, newB), and the two words it expects (oldA, oldB). The next entry's offset is the
       fifth dword of this one: the table ends where the next offset is zero. */
    struct Gfx34Entry {
        uint32_t offset;   /* +0x00 */
        uint32_t newA;     /* +0x04: the low word is written */
        uint32_t newB;     /* +0x08: the low word is written */
        uint32_t oldA;     /* +0x0C: the sign-extended low word read must equal it */
        uint32_t oldB;     /* +0x10 */
    };

    /* 0x4E19A0 (thiscall, no argument, ret 0; ecx is not read): the Gfx\34 check. Two FileRoutine calls on Gfx\34.gil with
       flags 1 (the first result is dropped); the second must equal 0x4DBFC203. Clears the read-only bit of Gfx\34.gfx, opens
       it read/write (share 0), requires its size to be 0x365FEE, reads the table words, scans the file for 0xA1 records and
       counts them (96 must be found), patches the table words when the first offset is not zero, then rescans and writes
       0x78 and 0x3B over each record of the form A1 00 1E 00. The original's bugs are kept: the attribute result is not
       checked, the handle is tested against 0 not -1, and a wrong size returns without CloseHandle. */
    static void CheckGfx34();

    /* slot 3, 0x4E1920 (thiscall, one stack argument; ret 4): the installation check. Runs the config table check, the
       graphics table check and the script check (game/InstallationCheck.hpp, all with the flags), traces the result, then
       the Gfx\34 check (CheckGfx34); returns the AND of the three results. */
    __attribute__((noinline)) bool CheckInstallation(int flags);

    /* The vtable slots 0 to 3 (the callers use them through the object at 0x7B89EC, one body each: vtcmp.py); one wrapper each
       (WrapperTrace.hpp): the vtable slot is called when S4R_WRAPPER_VIRTUAL is set, otherwise the member. */
    uint32_t CallLoadStartupConfigs()
    {
        S4R_COUNT_WRAPPER(CInstallationInfo_LoadStartupConfigs);
        if (S4R_WRAPPER_VIRTUAL(CInstallationInfo_LoadStartupConfigs))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(this, 0))(this);
        return LoadStartupConfigs();
    }
    uint32_t CallRunStartResources()
    {
        S4R_COUNT_WRAPPER(CInstallationInfo_RunStartResources);
        if (S4R_WRAPPER_VIRTUAL(CInstallationInfo_RunStartResources))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(this, 1))(this);
        return RunStartResources();
    }
    uint32_t CallLoadStartupGfx()
    {
        S4R_COUNT_WRAPPER(CInstallationInfo_LoadStartupGfx);
        if (S4R_WRAPPER_VIRTUAL(CInstallationInfo_LoadStartupGfx))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(this, 2))(this);
        return LoadStartupGfx();
    }
    bool CallCheckInstallation(int flags)
    {
        S4R_COUNT_WRAPPER(CInstallationInfo_CheckInstallation);
        if (S4R_WRAPPER_VIRTUAL(CInstallationInfo_CheckInstallation))
            return reinterpret_cast<bool (CC_THISCALL *)(void *, int)>(VFUNC(this, 3))(this, flags);
        return CheckInstallation(flags);
    }
};

static_assert(sizeof(CInstallationInfo) == 4, "CInstallationInfo is the vtable pointer only");
static_assert(offsetof(CInstallationInfo, vtable) == 0x00, "CInstallationInfo::vtable");
static_assert(sizeof(CInstallationInfo::Gfx34Entry) == 0x14, "CInstallationInfo::Gfx34Entry is 0x14 bytes");

} /* namespace game::info */

/* hook entry points (CInstallationInfo.cpp) */
void S4R_CInstallationInfo_Construct(void); /* 0x4E1990: no this (see the .cpp) */
uint32_t CC_THISCALL S4R_CInstallationInfo_LoadStartupConfigs(game::info::CInstallationInfo *self); /* 0x4E1350 (slot 0, ret 0) */
uint32_t CC_THISCALL S4R_CInstallationInfo_RunStartResources(game::info::CInstallationInfo *self);  /* 0x4E13D0 (slot 1, ret 0) */
uint32_t CC_THISCALL S4R_CInstallationInfo_LoadStartupGfx(game::info::CInstallationInfo *self);     /* 0x4E1390 (slot 2, ret 0) */
uint32_t CC_CDECL S4R_CInstallationInfo_LoadConfigFile(const char *name, uint32_t flags);       /* 0x4E11F0 (ret 0) */
uint32_t CC_CDECL S4R_CInstallationInfo_LoadGfxIndex(int index, uint32_t flags);                /* 0x4E1250 (ret 0) */
uint32_t CC_CDECL S4R_CInstallationInfo_FileRoutine(const char *name, uint32_t flags);          /* 0x4E0F60 (ret 0) */

bool CC_THISCALL S4R_CInstallationInfo_CheckInstallation(game::info::CInstallationInfo *self, int flags); /* 0x4E1920 (slot 3, ret 4) */
void CC_THISCALL S4R_CInstallationInfo_CheckGfx34(game::info::CInstallationInfo *self);                 /* 0x4E19A0 (ret 0) */

#endif

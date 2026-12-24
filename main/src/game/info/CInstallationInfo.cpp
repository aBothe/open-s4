/**
 * @file CInstallationInfo.cpp
 * @brief CInstallationInfo (namespace game::info)
 * @details
 *   CInstallationInfo (CInstallationInfo.hpp), the installation check object (vtable 0x5DBCA0, global at 0x7B89EC): the constructor (0x4E1990), slot 0 LoadStartupConfigs (0x4E1350), slot 1 RunStartResources (0x4E13D0), slot 2 LoadStartupGfx (0x4E1390), and their helpers LoadConfigFile (0x4E11F0) and LoadGfxIndex (0x4E1250). Slot 3 CheckInstallation (0x4E1920) is rebuilt at the end of this file; its callee 0x4E19A0 is original. The file routine 0x4E0F60 is FileRoutine. Checked: the build and checkrets only; not run in game.
 */

/* game/info/CInstallationInfo.cpp - CInstallationInfo: the constructor (0x4E1990) and the start-up loads (slots 0 to 2,
   0x4E1350, 0x4E13D0, 0x4E1390) with their helpers (0x4E11F0, 0x4E1250), and the file routine FileRoutine (0x4E0F60). */
#include "s4.h"
#include "game/InstallationCheck.hpp"
#include "game/info/CInstallationInfo.hpp"
#include "game/SConfigFileEntry.hpp"
#include "game/SGfxFileEntry.hpp"
#include "io/CFile.hpp"
#include "io/CFileEx.hpp"
#include "util/Adler32.hpp"
#include "util/GameHeap.hpp"
/* the start-up tables (the same tables as the installation check: InstallationCheck.cpp) */
#define CONFIG_STARTUP_TABLE      ((const ::SConfigFileEntry *)0x005DB980)  /* ends at a null name */
#define GFX_STARTUP_TABLE         ((const ::SGfxFileEntry *)0x005DBA40)     /* ends at a negative index */

using msvc6::CatchTypeFrame;

/* the try block of FileRoutine (0x4E0F60): the file is opened and read whole into a new buffer of size + 8 bytes (zeroed).
 * false when a CBBFileException was thrown (the original's catch (CBBFileException&) resumes after the try). */
static bool __attribute__((noinline)) TryReadWhole(io::CFileEx *f, const char *name, uint32_t *size, uint8_t **buf)
{
    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        S4R_CFileEx_OpenC(FileEx_Base(f), name, 6, 0, FILEEX_H, 0x5C);
        *size = (uint32_t)S4R_CFileEx_GetSize(f);
        if (*size != 0) {
            *buf = util::NewBytes<uint8_t>(*size + 8);
            memset(*buf, 0, *size + 8);
            S4R_CFileEx_Read(FileEx_Base(f), *buf, 1, (int)*size, FILEEX_H, 0x6E);
        }
        CatchType_End(frame);
        return true;
    }
    return false;
}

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
    FileRoutine("Script\\Internal\\StartResources.txt", 1);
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
    return FileRoutine(file, flags);
}

/* 0x4E1250: the six extensions in the original's order; each file's result is the next file's flags */
uint32_t CInstallationInfo::LoadGfxIndex(int index, uint32_t flags) {
    static const char *const kExtensions[6] = {"dil", "gil", "jil", "pi2", "pi4", "sil"};
    uint32_t acc = flags;
    for (int i = 0; i < 6; i++) {
        char file[0x200];
        crt_snprintf(file, 0x1FF, "Gfx\\%i.%s", index, kExtensions[i]);
        file[0x1FF] = '\0';
        acc = FileRoutine(file, acc);
    }
    return acc;
}

/* 0x4E0F60 (cdecl, the path and the flags; ret 0). The original's frame: the CFileEx is constructed (FileEx_Construct, the
 * inlined constructor), the file is opened, its size taken and read whole (TryReadWhole, the try block), the file is closed
 * (state 3), and when nothing was thrown and a buffer exists its Adler-32 (seeded with flags) is the result, else the flags.
 * The buffer is freed only on the success path. The object's destructor (FileEx_Destruct) closes it again and frees its
 * strings, as the inlined destructor of the original does. The original also writes the first byte of the name and of the
 * delimiters with the high byte of flags before their tidy; the tidy overwrites that byte, so it is not reproduced. */
uint32_t CInstallationInfo::FileRoutine(const char *name, uint32_t flags)
{
    if (name == nullptr || name[0] == '\0')
        return flags;
    io::CFileEx f;
    FileEx_Construct(&f);
    uint8_t *buf  = nullptr;
    uint32_t size = 0;
    const bool ok = TryReadWhole(&f, name, &size, &buf);
    S4R_CFileEx_Close(FileEx_Base(&f), FILEEX_H, 0x92);
    uint32_t result = flags;
    if (ok && buf != nullptr) {
        result = S4R_Adler32(buf, size, flags);
        util::Free(buf);
    }
    FileEx_Destruct(&f);
    return result;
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

/* 0x4E0F60 */
uint32_t CC_CDECL S4R_CInstallationInfo_FileRoutine(const char *name, uint32_t flags) {
    uint32_t r = game::info::CInstallationInfo::FileRoutine(name, flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4E1920 (slot 3; thiscall, one stack argument; ret 4): the installation check. */
bool CC_THISCALL S4R_CInstallationInfo_CheckInstallation(game::info::CInstallationInfo *self, int flags)
{
    bool r = self->CheckInstallation(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

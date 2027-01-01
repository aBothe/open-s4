/**
 * @file CInstallationInfo.cpp
 * @brief CInstallationInfo (namespace game::info)
 * @details
 *   CInstallationInfo (CInstallationInfo.hpp), the installation check object (vtable 0x5DBCA0, global at 0x7B89EC): the constructor (0x4E1990), slot 0 LoadStartupConfigs (0x4E1350), slot 1 RunStartResources (0x4E13D0), slot 2 LoadStartupGfx (0x4E1390), and their helpers LoadConfigFile (0x4E11F0) and LoadGfxIndex (0x4E1250). Slot 3 CheckInstallation (0x4E1920) is rebuilt at the end of this file, with its callee the Gfx\34 check (CheckGfx34, 0x4E19A0). The file routine 0x4E0F60 is FileRoutine. The checksums of slots 0 to 2 were compared with the original in game; slot 3 and CheckGfx34: build and checkrets only.
 */

/* game/info/CInstallationInfo.cpp - CInstallationInfo: the constructor (0x4E1990) and the start-up loads (slots 0 to 2,
   0x4E1350, 0x4E13D0, 0x4E1390) with their helpers (0x4E11F0, 0x4E1250), and the file routine FileRoutine (0x4E0F60). */
#include "msvc6.h"
#include "game/InstallationCheck.hpp"
#include "game/InstallationTables.hpp"
#include "game/info/CInstallationInfo.hpp"
#include "game/SConfigFileEntry.hpp"
#include "game/SGfxFileEntry.hpp"
#include "io/CFile.hpp"
#include "io/CFileEx.hpp"
#include "io/FileLookup.hpp"
#include "util/Adler32.hpp"
#include "util/GameHeap.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"
#include "thrown/CBBFileException.hpp"


/* the try block of FileRoutine (0x4E0F60): the file is opened and read whole into a new buffer of size + 8 bytes (zeroed).
 * false when a CBBFileException was thrown (the original's catch (CBBFileException&) resumes after the try). */
static bool __attribute__((noinline)) TryReadWhole(io::CFileEx *f, const char *name, uint32_t *size, uint8_t **buf)
{
    try {
        S4R_CFileEx_OpenC(FileEx_Base(f), name, 6, 0, FILEEX_H, 0x5C);
        *size = (uint32_t)S4R_CFileEx_GetSize(f);
        if (*size != 0) {
            *buf = util::NewBytes<uint8_t>(*size + 8);
            memset(*buf, 0, *size + 8);
            S4R_CFileEx_Read(FileEx_Base(f), *buf, 1, (int)*size, FILEEX_H, 0x6E);
        }
        return true;
    } catch (::CBBFileException &) {
    }
    return false;
}

namespace game::info {

namespace {
/* the object's storage (the original's global at 0x7B89EC, moved here): zeroed, and the constructor sets the vptr */
alignas(8) uint8_t s_installationInfoStorage[sizeof(CInstallationInfo)];
} /* namespace */

CInstallationInfo &CInstallationInfo::Instance() {
    return *reinterpret_cast<CInstallationInfo *>(s_installationInfoStorage);
}

/* 0x4E1990: constructs the object at Instance(); the vptr is the class's own */
void CInstallationInfo::ConstructInstance() {
    new (&Instance()) CInstallationInfo;
}

/* 0x4E1350 (slot 0): the config table; the byte at +4 of an entry (the struct's pad) selects it. The checksum starts at 1,
 * runs through the selected files and is returned in eax: WinMain keeps it, and joining a multiplayer game compares it. */
uint32_t CInstallationInfo::LoadStartupConfigs() {
    uint32_t checksum = 1;
    for (const ::SConfigFileEntry *entry = game::InstallationTables::ConfigFiles(); entry->name != nullptr; entry++) {
        if (static_cast<uint8_t>(entry->pad) != 0)
            checksum = LoadConfigFile(entry->name, checksum);
    }
    return checksum;
}

/* 0x4E13D0 (slot 1): the checksum of the start resources script, seeded with 1, returned in eax */
uint32_t CInstallationInfo::RunStartResources() {
    return FileRoutine("Script\\Internal\\StartResources.txt", 1);
}

/* 0x4E1390 (slot 2): the graphics table; the loop ends at the first negative index. The checksum chains as in slot 0. */
uint32_t CInstallationInfo::LoadStartupGfx() {
    uint32_t checksum = 1;
    for (const ::SGfxFileEntry *entry = game::InstallationTables::GfxFiles(); entry->index >= 0; entry++) {
        if (static_cast<uint8_t>(entry->pad) != 0)
            checksum = LoadGfxIndex(entry->index, checksum);
    }
    return checksum;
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

/* 0x4E0F60 (cdecl, the path and the flags; ret 0). The original's frame: the CFileEx is constructed (the
 * inlined constructor), the file is opened, its size taken and read whole (TryReadWhole, the try block), the file is closed
 * (state 3), and when nothing was thrown and a buffer exists its Adler-32 (seeded with flags) is the result, else the flags.
 * The buffer is freed only on the success path. The object's destructor closes it again and frees its
 * strings, as the inlined destructor of the original does. The original also writes the first byte of the name and of the
 * delimiters with the high byte of flags before their tidy; the tidy overwrites that byte, so it is not reproduced. */
uint32_t CInstallationInfo::FileRoutine(const char *name, uint32_t flags)
{
    if (name == nullptr || name[0] == '\0')
        return flags;
    /* many of the listed files do not exist; the original finds that out by the exception of the open */
    if (!io::CanOpenFile(name))
        return flags;
    io::CFileEx f;
    uint8_t *buf  = nullptr;
    uint32_t size = 0;
    const bool ok = TryReadWhole(&f, name, &size, &buf);
    S4R_CFileEx_Close(FileEx_Base(&f), FILEEX_H, 0x92);
    uint32_t result = flags;
    if (ok && buf != nullptr) {
        result = S4R_Adler32(buf, size, flags);
        util::Free(buf);
    }
    return result;
}

/* 0x4E19A0 (thiscall, no argument, ret 0; ecx is not read): the Gfx\34 check. The listing, with the stack slots named by
 * their offset from the body's esp (B): nread = B+0x14 (the ReadFile and WriteFile count), cur = B+0x13 (the byte the scans
 * read), w1 = B+0x18 and w2 = B+0x1C (the word pairs). The body runs once (the two loops of the listing are "for (i = 0;
 * i < 1; ++i) for (j = 0; j < 1; ++j)"), so it is written straight-line. The original's bugs are kept: the attribute result
 * is not checked, the handle is tested against 0, and a wrong size returns without CloseHandle. */
void CInstallationInfo::CheckGfx34()
{
    /* two file routine calls on Gfx\34.gil; the first result is dropped, the second must be 0x4DBFC203 */
    FileRoutine("Gfx\\34.gil", 1);
    if (FileRoutine("Gfx\\34.gil", 1) != 0x4DBFC203u)
        return;

    const DWORD attr = GetFileAttributesA("Gfx\\34.gfx");
    if ((attr & 1) != 0)
        SetFileAttributesA("Gfx\\34.gfx", attr ^ 1);

    HANDLE h = CreateFileA("Gfx\\34.gfx", 0xC0000000u, 0, NULL, 3 /* OPEN_EXISTING */, 0x80 /* NORMAL */, NULL);
    if (h == NULL)
        return;
    if (GetFileSize(h, NULL) != 0x365FEEu)
        return;

    DWORD nread = 0;
    uint8_t cur = 0;
    uint16_t w1 = 0;
    uint16_t w2 = 0;
    /* 0x5DBB48 of the original; an offset of 0 ends it */
    static constexpr Gfx34Entry table[17] = {
        {0xC2205, 123, 170, 159, 142},
        {0xC70C3, 123, 170, 159, 142},
        {0xCBC1C, 123, 170, 159, 142},
        {0xD0886, 123, 170, 159, 142},
        {0xD5607, 123, 170, 159, 142},
        {0xD98C1, 123, 170, 159, 142},
        {0xDE502, 115, 140, 151, 112},
        {0xE346F, 116, 124, 152, 96},
        {0xE7EC2, 87, 133, 123, 105},
        {0xEBCDC, 87, 133, 123, 105},
        {0xEFFA2, 87, 133, 123, 105},
        {0xF4849, 112, 151, 148, 123},
        {0xF9684, 101, 167, 137, 139},
        {0xFE228, 88, 170, 124, 142},
        {0x102D4B, 88, 170, 124, 142},
        {0x107636, 88, 170, 124, 142},
        {0, 0, 0, 0, 0},
    };
    /* reads one byte into cur; false at the end of the file (nread is then 0) */
    auto read1 = [&]() -> bool {
        ReadFile(h, &cur, 1, &nread, NULL);
        return nread != 0;
    };

    /* 1. the table check: the words at each entry's offset, sign-extended, must equal oldA and oldB. The loop goes on
     * while the next entry's offset is not zero (the first entry is checked only when its offset is not zero). */
    if (table[0].offset != 0) {
        const Gfx34Entry *e = table;
        for (;;) {
            SetFilePointer(h, static_cast<LONG>(e->offset), NULL, FILE_BEGIN);
            ReadFile(h, &w1, 2, &nread, NULL);
            ReadFile(h, &w2, 2, &nread, NULL);
            if (static_cast<int32_t>(static_cast<int16_t>(w1)) != static_cast<int32_t>(e->oldA))
                goto close;
            if (static_cast<int32_t>(static_cast<int16_t>(w2)) != static_cast<int32_t>(e->oldB))
                goto close;
            const uint32_t next = (e + 1)->offset;
            ++e;
            if (next == 0)
                break;
        }
    }

    /* 2. the scan: from the start, a record is A1 00 1E 00 (the count of records is kept in records) */
    SetFilePointer(h, 0, NULL, FILE_BEGIN);
    if (!read1())
        goto close;
    {
        uint32_t records = 0;
        for (;;) {
            if (cur == 0xA1) {
                if (!read1())
                    break;
                if (cur != 0)
                    continue;
                if (!read1())
                    break;
                if (cur != 0x1E)
                    continue;
                if (!read1())
                    break;
                if (cur != 0)
                    continue;
                ++records;
                if (!read1())
                    break;
                continue;
            }
            if (!read1())
                break;
        }
        if (records != 0x60)
            goto close;
    }

    /* 3. when the first offset is not zero, each entry's new words are written at its offset (write word newA, then word
     * newB, the file pointer going on from there). */
    if (table[0].offset != 0) {
        const Gfx34Entry *p = table;
        uint32_t off = table[0].offset;
        do {
            SetFilePointer(h, static_cast<LONG>(off), NULL, FILE_BEGIN);
            w1 = static_cast<uint16_t>(p->newA);
            w2 = static_cast<uint16_t>(p->newB);
            WriteFile(h, &w1, 2, &nread, NULL);
            WriteFile(h, &w2, 2, &nread, NULL);
            off = (p + 1)->offset;
            ++p;
        } while (off != 0);
    }

    /* 4. the rescan from the start: each record A1 00 1E 00 gets 0x78 and 0x3B written over its first four bytes (the file
     * pointer goes back 4 bytes first). */
    SetFilePointer(h, 0, NULL, FILE_BEGIN);
    cur = 0;
    if (!read1())
        goto close;
    w1 = 0x78;
    w2 = 0x3B;
    for (;;) {
        if (cur == 0xA1) {
            if (!read1())
                break;
            if (cur != 0)
                continue;
            if (!read1())
                break;
            if (cur != 0x1E)
                continue;
            if (!read1())
                break;
            if (cur != 0)
                continue;
            SetFilePointer(h, -4, NULL, FILE_CURRENT);
            WriteFile(h, &w1, 2, &nread, NULL);
            WriteFile(h, &w2, 2, &nread, NULL);
            if (!read1())
                break;
            continue;
        }
        if (!read1())
            break;
    }

close:
    CloseHandle(h);
}

/* 0x4E1920 (slot 3; thiscall, one stack argument; ret 4). Listing order: the trace "Checking installation..." (level 1,
 * cdecl); the config table check (0x4E1580, flags), its result AND 1; the graphics table check (0x4E15C0, flags), AND;
 * the script check (0x4E1600, flags), AND; the trace "Installation check: %s!" with "OK" when the result is nonzero, else
 * "Failed" (level 1, cdecl); then the Gfx\34 check (CheckGfx34) on this. Returns the result. */
bool CInstallationInfo::CheckInstallation(int flags)
{
    BBSupportTracePrintF(1, "Checking installation...");
    uint8_t ok = static_cast<uint8_t>(S4R_CheckConfigFiles(flags)) & 1;
    ok &= static_cast<uint8_t>(S4R_CheckGfxFiles(flags));
    ok &= static_cast<uint8_t>(S4R_CheckInstallationScript(flags));
    BBSupportTracePrintF(1, "Installation check: %s!", ok != 0 ? "Ok" : "Failed");
    CheckGfx34();
    return ok != 0;
}

} /* namespace game::info */

/* 0x4E1350 (slot 0) */
uint32_t CC_THISCALL S4R_CInstallationInfo_LoadStartupConfigs(game::info::CInstallationInfo *self) {
    const uint32_t checksum = self->game::info::CInstallationInfo::LoadStartupConfigs();
    S4R_NO_TAIL_JUMP();
    return checksum;
}

/* 0x4E13D0 (slot 1) */
uint32_t CC_THISCALL S4R_CInstallationInfo_RunStartResources(game::info::CInstallationInfo *self) {
    const uint32_t checksum = self->game::info::CInstallationInfo::RunStartResources();
    S4R_NO_TAIL_JUMP();
    return checksum;
}

/* 0x4E1390 (slot 2) */
uint32_t CC_THISCALL S4R_CInstallationInfo_LoadStartupGfx(game::info::CInstallationInfo *self) {
    const uint32_t checksum = self->game::info::CInstallationInfo::LoadStartupGfx();
    S4R_NO_TAIL_JUMP();
    return checksum;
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
    bool r = self->game::info::CInstallationInfo::CheckInstallation(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4E19A0 (thiscall, no argument, ret 0; ecx is not read): the Gfx\34 check. */
void CC_THISCALL S4R_CInstallationInfo_CheckGfx34(game::info::CInstallationInfo *self)
{
    (void)self;
    game::info::CInstallationInfo::CheckGfx34();
    S4R_NO_TAIL_JUMP();
}

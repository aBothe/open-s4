/* game/CCDDrive.cpp - the CD drive check (0x4DFE10, 0x4DFE50, 0x4DFDC0), see game/CCDDrive.hpp */
#include "engine/ExeImage.hpp"
#include "engine/ForBuild.hpp"
#include "s4.h"
#include "game/CCDDrive.hpp"
#include "engine/IGuiEngine.hpp"
#include "BBSupportImports.h"
#include "msvc6_msvcp.h"

#define S4R_CCDDRIVE_NAMES ((const char *const *)EXE_ADDRESS(0x005DA904))
/* the table of CD file names has one more entry in 2.50.1516 (0x5DA904-0x5DA928) than in 2.50.1508 */
#define S4R_CCDDRIVE_NAME_COUNT engine::ForBuild(9, 8)

/* the vtable of CCDDrive (RTTI ".?AVCCDDrive@@") */
static inline const uintptr_t kCCDDriveVtable = EXE_ADDRESS(0x005DA930);

/* 0x4DFDA0 (thiscall, no arguments, ret 0; this comes back in eax): stores the vtable, zeroes the cache at +4 and the letter bytes
 * at +8: nine in 2.50.1516, eight in 2.50.1508 (its ninth byte at +0x10 is never written and never read there) */
CCDDrive::CCDDrive() : vtable(kCCDDriveVtable), driveTypeCache(0)
{
    const int zeroedLetterBytes = engine::ForBuild(9, 8);
    for (int i = 0; i < zeroedLetterBytes; ++i)
        driveLetters[i] = 0;
}

CCDDrive *CC_THISCALL S4R_CCDDrive_ctor(CCDDrive *self)
{
    new (self) CCDDrive();
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x4DFDC0 (cdecl): a null or empty path finds nothing; otherwise FindFirstFileA decides, and its handle is closed */
bool CC_CDECL CCDDrive::FileExists(const char *path)
{
    if (path == nullptr || *path == '\0')
        return false;
    WIN32_FIND_DATAA data;
    HANDLE found = FindFirstFileA(path, &data);
    if (found == INVALID_HANDLE_VALUE)
        return false;
    FindClose(found);
    return true;
}

/* 0x4DFE10 (thiscall, one argument): the cache at +4 is set to -1 when it is zero (0x4DFE00 returns -1; the stored value is not
 * read here); the type is then GetDriveTypeA of "<letter>:\" */
uint32_t CCDDrive::DriveType(char letter)
{
    if (driveTypeCache == 0)
        driveTypeCache = -1;
    char root[4] = {'C', ':', '\\', '\0'};
    root[0] = letter;
    return GetDriveTypeA(root);
}

/* 0x4DFE50 (vtable slot 0) */
int CCDDrive::ProbeDrive(char letter)
{
    char c = letter;
    if (engine::RunningExeBuild() == engine::ExeBuild::Reference) {
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 0x20);
    } else {
        /* 2.50.1508 upper-cases only 'z' and above: its check for 'z' jumps on less */
        if (c >= 'a' && c >= 'z')
            c = (char)(c - 0x20);
    }
    if (c < 'A' || c > 'Z')
        return 0;
    if (DriveType(c) != DRIVE_CDROM)
        return 0;
    for (int i = 0; i < S4R_CCDDRIVE_NAME_COUNT; ++i) {
        const char *name = S4R_CCDDRIVE_NAMES[i];
        if (name == nullptr)
            continue;
        char path[0x100];
        wsprintfA(path, engine::ForBuild<const char *>("%c\\%s", "%c:\\%s"), c, name);
        if (FileExists(path))
            return i;
    }
    return 0;
}

uint32_t CC_THISCALL S4R_CCDDrive_DriveType(CCDDrive *self, char letter)
{
    uint32_t type = self->DriveType(letter);
    S4R_NO_TAIL_JUMP();
    return type;
}

/* the rule of SetDriveLetter: a probe result (ProbeDrive of a letter, not 0) fits the table index: the result equals the index or
 * is 1, or the index is 1, or the result is 5 and the index is 2..4, or the index is 5 and the result is 2..4, or the result is 7
 * and the index is 2..4 or 6, or the index is 7 and the result is 2..4 or 6 */
static bool ProbeFitsIndex(int32_t probe, int32_t index)
{
    bool probeIsEarly = probe == 2 || probe == 3 || probe == 4;
    bool indexIsEarly = index == 2 || index == 3 || index == 4;
    if (probe == index || probe == 1 || index == 1)
        return true;
    if (probe == 5 && indexIsEarly)
        return true;
    if (index == 5 && probeIsEarly)
        return true;
    if (probe == 7 && (indexIsEarly || index == 6))
        return true;
    return index == 7 && (probeIsEarly || probe == 6);
}

/* 0x4DFEF0 (vtable slot 1). Reference (2.50.1516): the letter is kept when its probe fits the index, else the entry becomes '.'.
 * 2.50.1508 (the else branch, from listing 0x4DE4C0): the indices are 1..7 (8 gives 0), and when the letter does not fit, the
 * letters 'A'..'Z' other than it are probed in turn; the first one that fits is stored, none gives 0. */
char CCDDrive::SetDriveLetter(int32_t index)
{
    if (index <= 0 || index >= engine::ForBuild(9, 8))
        return 0;
    char letter = driveLetters[index];
    if (engine::RunningExeBuild() == engine::ExeBuild::Reference) {
        int32_t probe = ProbeDrive(letter);
        bool keep = probe != 0 && ProbeFitsIndex(probe, index);
        char result = keep ? letter : '.';
        driveLetters[index] = result;
        return result;
    }
    int32_t letterProbe = ProbeDrive(letter);
    if (letterProbe != 0 && ProbeFitsIndex(letterProbe, index)) {
        driveLetters[index] = letter;
        return letter;
    }
    for (char candidate = 'A'; candidate <= 'Z'; ++candidate) {
        if (candidate == letter)
            continue;
        int32_t probe = ProbeDrive(candidate);
        if (probe != 0 && ProbeFitsIndex(probe, index)) {
            driveLetters[index] = candidate;
            return candidate;
        }
    }
    driveLetters[index] = 0;
    return 0;
}

char CC_THISCALL S4R_CCDDrive_SetDriveLetter(CCDDrive *self, int32_t index)
{
    char result = self->SetDriveLetter(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

int CC_THISCALL S4R_CCDDrive_ProbeDrive(CCDDrive *self, char letter)
{
    int index = self->ProbeDrive(letter);
    S4R_NO_TAIL_JUMP();
    return index;
}

/* MSVCP60 std::string _Copy(n) (thiscall, one argument; import 0x5C155C), not in msvc6_string.h */
/* the two empty strings of the original: the default name (0x6829C4) and the directory between drive and name (0x5DA928) */
#define S4R_CCDDRIVE_SUBDIR       ((const char *)EXE_ADDRESS(0x005DA928))

/* SetDriveLetter through the vtable (slot 1), as the listing calls it: the object's dword at +0 is the vtable */
static char CallSetDriveLetter(CCDDrive *self, int32_t index)
{
    void **vt = *(void ***)self;
    return ((char (CC_THISCALL *)(CCDDrive *, int32_t))vt[1])(self, index);
}

/* The store at the end of FindOnDrive (0x4E01B3..0x4E0257 and 0x4E0320..0x4E03C6, the same code twice): copies the n bytes at
 * src into the string, reusing its buffer when the reference count byte in front of it allows it. Returns nothing; the caller
 * returns its own al. */
static void StoreFoundPath(msvc6::MsvcString *out, const char *src, unsigned n)
{
    bool copyNow = false;
    if (out->ptr != nullptr) {
        uint8_t *count = (uint8_t *)out->ptr - 1;
        if (*count != 0 && *count != 0xFF) {
            if (n == 0) {
                /* the buffer is shared: give up one reference and reset the string without freeing */
                --*count;
                MSVCP60_Tidy(out, false);
                return;
            }
            /* a shared buffer with bytes to store: _Copy(n) at once, without the size check */
            copyNow = true;
        }
    }
    if (copyNow) {
        msvcp_string_copy_buffer(out, n);
    } else {
        if (n == 0) {
            MSVCP60_Tidy(out, true);
            return;
        }
        if (out->res > 0x1F || out->res < n) {
            MSVCP60_Tidy(out, true);
            msvcp_string_copy_buffer(out, n);
        }
    }
    __builtin_memcpy(out->ptr, src, n);
    out->len = n;
    out->ptr[n] = '\0';
}

/* 0x4E0050 (vtable slot 2; thiscall, three stack arguments: out, name, flags; ret 0xC; returns bool). The listing's labels are
 * kept as gotos: the paths join in the same order. The name is the empty default when null. Every path that stores a text
 * returns true, the default store of the empty name returns false. The argument at +4 is out (the first pushed last). */
bool CCDDrive::FindOnDrive(msvc6::MsvcString *out, const char *name, uint32_t flags)
{
    char letter = 0;          /* bl */
    char text[0x100];         /* the output text (the listing's buffer at esp+0x110) */
    uint8_t searched[0x100];  /* the drive letters already tested (esp+0x10), indexed by the letter */
    char path[0x400];         /* the search path (esp+0x510) */

    if (name == nullptr)
        name = engine::IGuiEngine::EmptyText();
    if ((flags & 1) != 0 && FileExists(name))
        goto dotPath;

    if ((flags & 0x400000) != 0) {
        __builtin_memset(searched, 0, sizeof(searched));
        __builtin_memset(path, 0, sizeof(path));
        for (int32_t index = 1; index < S4R_CCDDRIVE_NAME_COUNT; ++index) {
            letter = CallSetDriveLetter(this, index);
            if (letter == 0)
                continue;
            if (searched[(uint8_t)letter] != 0)
                continue;
            searched[(uint8_t)letter] = 1;
            wsprintfA(path, engine::ForBuild<const char *>("%c\\%s\\%s", "%c:\\%s\\%s"), (int)letter, S4R_CCDDRIVE_SUBDIR, name);
            if (engine::RunningExeBuild() == engine::ExeBuild::Reference)
                BBSupportTracePrint(1, path);
            if (FileExists(path))
                goto foundLetter;
        }
        /* no drive: the loop left letter at 0 */
        goto noLetterCheck;
    }

    if ((flags & 2) != 0) {
        letter = CallSetDriveLetter(this, 1);
        goto foundLetter;
    }
    for (int32_t index = 1; index < S4R_CCDDRIVE_NAME_COUNT; ++index) {
        if ((flags & (1u << index)) != 0) {
            letter = CallSetDriveLetter(this, index);
            if (letter != 0)
                goto tailCheck;
        }
    }
    goto foundLetter;

foundLetter:
    if (letter != 0)
        goto tailCheck;

noLetterCheck:
    if ((flags & 0x10000) != 0)
        goto dotPath;
    /* no letter and no bit 0x10000: the default (empty) text is stored, the result is false */
    {
        unsigned n = (unsigned)strlen(engine::IGuiEngine::EmptyText());
        StoreFoundPath(out, engine::IGuiEngine::EmptyText(), n);
    }
    return false;

tailCheck:
    if (letter != '@')
        goto letterText;

dotPath:
    if ((flags & 0x20000) != 0)
        wsprintfA(text, ".\\");
    else
        wsprintfA(text, ".\\%s", name);
    goto storeText;

letterText:
    if ((flags & 0x20000) == 0)
        wsprintfA(text, engine::ForBuild<const char *>("%c\\%s\\%s", "%c:\\%s\\%s"), (int)letter, S4R_CCDDRIVE_SUBDIR, name);
    else
        wsprintfA(text, engine::ForBuild<const char *>("%c\\%s\\", "%c:\\%s\\"), (int)letter, S4R_CCDDRIVE_SUBDIR);

storeText:
    if (engine::RunningExeBuild() == engine::ExeBuild::Reference)
        BBSupportTracePrint(1, text);
    {
        unsigned n = (unsigned)strlen(text);
        StoreFoundPath(out, text, n);
    }
    return true;
}

bool CC_THISCALL S4R_CCDDrive_FindOnDrive(CCDDrive *self, msvc6::MsvcString *out, const char *name, uint32_t flags)
{
    bool result = self->FindOnDrive(out, name, flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

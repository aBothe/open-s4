/* game/CCDDrive.cpp - the CD drive check (0x4DFE10, 0x4DFE50, 0x4DFDC0), see game/CCDDrive.hpp */
#include "s4.h"
#include "game/CCDDrive.hpp"

#define S4R_CCDDRIVE_NAMES ((const char *const *)0x005DA904)
#define S4R_CCDDRIVE_NAME_COUNT 8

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
    if (c >= 'a' && c <= 'z')
        c = (char)(c - 0x20);
    if (c < 'A' || c > 'Z')
        return 0;
    if (DriveType(c) != DRIVE_CDROM)
        return 0;
    for (int i = 0; i < S4R_CCDDRIVE_NAME_COUNT; ++i) {
        const char *name = S4R_CCDDRIVE_NAMES[i];
        if (name == nullptr)
            continue;
        char path[0x100];
        wsprintfA(path, "%c\\%s", c, name);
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

/* 0x4DFEF0 (vtable slot 1). The letter at index is probed (slot 0). The letter is kept when the probe result fits the index:
 * the result equals the index or is 1, or the index is 1, or the result is 5 and the index is 2..4, or the index is 5 and the result
 * is 2..4, or the result is 7 and the index is 2..4 or 6, or the index is 7 and the result is 2..4 or 6. Otherwise the entry becomes '.'.
 * A probe result of 0 also gives '.'. The entry is returned. */
char CCDDrive::SetDriveLetter(int32_t index)
{
    if (index <= 0 || index >= 9)
        return 0;
    char letter = driveLetters[index];
    int32_t probe = ProbeDrive(letter);
    bool probeIsEarly = probe == 2 || probe == 3 || probe == 4;
    bool indexIsEarly = index == 2 || index == 3 || index == 4;
    bool keep = false;
    if (probe != 0) {
        if (probe == index || probe == 1 || index == 1)
            keep = true;
        else if (probe == 5 && indexIsEarly)
            keep = true;
        else if (index == 5 && probeIsEarly)
            keep = true;
        else if (probe == 7 && (indexIsEarly || index == 6))
            keep = true;
        else if (index == 7 && (probeIsEarly || probe == 6))
            keep = true;
    }
    char result = keep ? letter : '.';
    driveLetters[index] = result;
    return result;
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

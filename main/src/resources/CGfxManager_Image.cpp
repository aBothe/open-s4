/*
 * CGfxManager_Image.cpp - CGfxManager: image lookups of the getters 0x587EB0, 0x587F90, 0x587FF0 and 0x588080.
 *
 * None of them has a caller in S4_Main.exe (a scan of the direct calls and of the stored pointers finds none).
 * They use FindImageEntry (0x5880B0, in CGfxManager.cpp), which 0x587EB0, 0x587F90 and 0x588080 call. No test can run them.
 */
#include "msvc6.h"
#include "resources/CGfxManager.hpp"

using resources::CGfxManager;

/* 0x587EB0 (thiscall, five arguments: out, file, job, dir, frame; ret 0x14; returns eax).
   Building files 10..18: the job is a .dil entry (the direction), the frame is its image; out[0] = the image, out[1] = the
   palette of the image found by FindImageEntry, and eax is that image's index (-1 when none).
   Other files: the job is a .jil entry, dir a direction of it, frame an image of that: out[0] = the image, out[1] = the
   palette of the job, and eax is the palette. */
uintptr_t CGfxManager::GetJobFrameImage(uintptr_t *out, unsigned file, unsigned job, int dir, unsigned frame)
{
    if (job >= 0x16E)
        job = 0;
    if (file >= 10 && file < 19) {
        uintptr_t *frames = reinterpret_cast<uintptr_t *>(dil[file].data[5 + job]);
        LastGetterG()     = reinterpret_cast<uintptr_t>(frames);
        uintptr_t image   = frames[frame];
        LastGetterH()     = image;
        /* the image number: the frame's position in the .gil list (entry - list - 0x14) / 4, plus the frame; the
           unsigned sum is taken as signed for the shift, as the original does */
        const uint32_t entryBytes = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(frames)) + 4u * frame - 0x14u -
                                    static_cast<uint32_t>(reinterpret_cast<uintptr_t>(gil[file].data));
        const int32_t imageNumber = static_cast<int32_t>(entryBytes) >> 2;
        int32_t indexOut = 0;
        int32_t entryOut = 0;
        int32_t subEntryOut = 0;
        int32_t frameOut = 0;
        FindImageEntry(file, static_cast<unsigned>(imageNumber), &indexOut, &entryOut, &subEntryOut, &frameOut);
        out[0] = image;
        out[1] = paletteIndex[file][5 + indexOut];
        return static_cast<uintptr_t>(static_cast<int32_t>(indexOut));
    }

    uintptr_t *directions = reinterpret_cast<uintptr_t *>(jil[file].data[5 + job]);
    LastGetterG()         = reinterpret_cast<uintptr_t>(directions);
    LastGetterH()         = directions[dir];
    uintptr_t image       = reinterpret_cast<uintptr_t *>(directions[dir])[frame];
    LastGetterG()         = image;
    out[0]                = image;
    out[1]                = paletteIndex[file][5 + job];
    return out[1];
}

/* 0x587F90 (thiscall, three arguments: out, file, imageNumber; ret 0xC; returns eax).
   out[0] = the image of gil[file] with that number. FindImageEntry gives the index of the image: when it is not -1,
   out[1] = the palette of that index. eax = the index. */
int CGfxManager::GetImageByNumber(uintptr_t *out, unsigned file, unsigned imageNumber)
{
    out[0] = gil[file].data[5 + imageNumber];
    int32_t indexOut = 0;
    int32_t entryOut = 0;
    int32_t subEntryOut = 0;
    int32_t frameOut = 0;
    FindImageEntry(file, imageNumber, &indexOut, &entryOut, &subEntryOut, &frameOut);
    if (indexOut != -1)
        out[1] = paletteIndex[file][5 + indexOut];
    return indexOut;
}

/* 0x587FF0 (thiscall, three arguments: file, job, direction; ret 0xC; returns al).
   The GUI file (m_guiFile): true only for direction 0.
   Building files 10..18: false for a direction other than 0; else true when the .dil entry of the job is not the first
   image (gil start + 0x14). Other files: true when the direction entry of the job's .jil list is not the empty direction
   (dil[file].data[5]).
   eax: the original leaves the high bits of eax as they were; only al is the result. */
bool CGfxManager::HasDirectionImage(unsigned file, unsigned job, unsigned direction)
{
    if (file == static_cast<unsigned>(m_guiFile))
        return direction == 0;
    if (file >= 10 && file < 19) {
        if (direction != 0)
            return false;
        return dil[file].data[5 + job] != reinterpret_cast<uintptr_t>(gil[file].data) + 0x14;
    }
    uintptr_t *directions = reinterpret_cast<uintptr_t *>(jil[file].data[5 + job]);
    return directions[direction] != dil[file].data[5];
}

/* 0x588080 (thiscall, five arguments: file, value, entryOut, subEntryOut, frameOut; ret 0x14; returns al).
   FindImageEntry with a local index that is dropped. */
bool CGfxManager::FindImageEntryWithoutIndex(unsigned file, unsigned value, int *entryOut, int *subEntryOut, int *frameOut)
{
    int32_t indexOut = 0;
    return FindImageEntry(file, value, &indexOut, entryOut, subEntryOut, frameOut);
}

extern "C" {

uintptr_t CC_THISCALL S4R_CGfxManager_GetJobFrameImage(CGfxManager *self, uintptr_t *out, unsigned file, unsigned job, int dir,
                                                       unsigned frame)
{
    const uintptr_t result = self->GetJobFrameImage(out, file, job, dir, frame);
    S4R_NO_TAIL_JUMP();
    return result;
}

int CC_THISCALL S4R_CGfxManager_GetImageByNumber(CGfxManager *self, uintptr_t *out, unsigned file, unsigned imageNumber)
{
    const int result = self->GetImageByNumber(out, file, imageNumber);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGfxManager_HasDirectionImage(CGfxManager *self, unsigned file, unsigned job, unsigned direction)
{
    const bool result = self->HasDirectionImage(file, job, direction);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CGfxManager_FindImageEntryWithoutIndex(CGfxManager *self, unsigned file, unsigned value, int *entryOut,
                                                            int *subEntryOut, int *frameOut)
{
    const bool result = self->FindImageEntryWithoutIndex(file, value, entryOut, subEntryOut, frameOut);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* extern "C" */

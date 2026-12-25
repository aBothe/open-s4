/* GuiEventHit.cpp - 0x18805FF0, 0x188061E0, 0x18806260, 0x18806720 and 0x18806800 of GuiEngine2.dll, written from the listing.
 * Stack arguments are cdecl (the caller pops). The originals compare with signed jl/jg and unsigned jb/jae where the listing
 * shows it; the MSVCRT string functions are the GUI_* macros of GuiImports.hpp and GuiEventHit.hpp. */
#include <stdint.h>
#include "engine/guiengine/GuiEngineConstants.hpp"
#include "engine/guiengine/GuiEventHit.hpp"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiImports.hpp"

namespace engine::guiengine {

namespace {

/* the number of open slots (OpenedDialog 0..13) */
const uint32_t kOpenSlots = 14;

/* the text buffer of the two string edits: 0x12C bytes, the rest of their frame */
const size_t kTextBuffer = 0x12C;

/* the out block of the owner lookup of OwnerMaskHit, 0x2D0 bytes: the original reserves that much (sub esp 0x2D4) and the
 * lookup may fill more than the first two dwords. image is the mask block pointer (guess: out[0]), extra is unused here. */
struct OwnerMaskBlock {
    uint32_t image;
    uint32_t extra;
    uint8_t rest[0x2D0 - 8];
};
static_assert(sizeof(OwnerMaskBlock) == 0x2D0, "OwnerMaskBlock");

/* owner lookup, slot 0 of the owner object: thiscall, (out, key). The originals push the key first, so out is the first
 * argument. The callee pops both. (Same as the lookup of RebuiltGuiEngine_OwnerImage.cpp.) */
typedef void (CC_THISCALL *OwnerLookupFn)(void *owner, OwnerMaskBlock *out, uint32_t key);

/* the open dialog of an open slot value (dialog index + 1): its record, read from the offset table at set + 0x10 + index * 4 */
GuiDialogRecord *RecordOfOpened(uint8_t *set, int32_t opened)
{
    int32_t offset = *reinterpret_cast<int32_t *>(set + 0x10 + (opened - 1) * 4);
    return reinterpret_cast<GuiDialogRecord *>(set + offset);
}

/* the rectangle test of the originals: outside when x or y lies before the left/top edge or after left + width / top + height */
bool InRect(int32_t x, int32_t y, int32_t left, int32_t top, int32_t width, int32_t height)
{
    if (x < left || y < top)
        return false;
    if (x > left + width || y > top + height)
        return false;
    return true;
}

/* the dialog rectangle (x, y, w, h of the record) */
bool DialogContains(const GuiDialogRecord *d, int32_t x, int32_t y)
{
    return InRect(x, y, d->x, d->y, d->w, d->h);
}

/* the control rectangle: its position is relative to the dialog (ctrl.x + rec.x, ctrl.y + rec.y) */
bool ControlContains(const GuiDialogRecord *d, const GuiControl *c, int32_t x, int32_t y)
{
    return InRect(x, y, d->x + c->x, d->y + c->y, c->w, c->h);
}

/* the owner lookup: the owner's slot 0 with &out and the key of the dialog */
void LookupOwnerMask(uint16_t key, OwnerMaskBlock *out)
{
    void *owner = GuiOwner;
    void **vtable = *static_cast<void ***>(owner);
    reinterpret_cast<OwnerLookupFn>(vtable[0])(owner, out, key);
}

} /* namespace */

/* 0x18805FF0 (cdecl, ret): see GuiEventHit.hpp. The arguments (listing): x at arg0, y at arg1, outCtrl at arg2, outSlot at arg3,
 * outIndex at arg4. */
bool GuiEventHit::FindControlAt(int32_t x, int32_t y, GuiControl **outCtrl, int32_t *outSlot, int32_t *outIndex)
{
    /* the originals zero outCtrl, then outIndex, then outSlot */
    *outCtrl = nullptr;
    *outIndex = 0;
    *outSlot = 0;

    uint8_t *set = GuiSetBase;
    if (set == nullptr)
        return false;

    /* the open slots from the last (13) down to the first (0): the first dialog that holds the point decides */
    for (int32_t slot = kOpenSlots - 1; slot >= 0; --slot) {
        int32_t opened = OpenedDialogs[static_cast<uint32_t>(slot)];
        if (opened == 0)
            continue;
        GuiDialogRecord *d = RecordOfOpened(set, opened);
        if (!DialogContains(d, x, y))
            continue;

        int32_t count = d->controlCount;
        if (count <= 0)
            return false;

        GuiControl *c = d->Controls();
        for (int32_t k = 0; k < count; ++k, ++c) {
            if ((c->flags & 0x0C) != 0)
                continue;
            if (!ControlContains(d, c, x, y))
                continue;

            if (c->type != 0x10) {
                *outCtrl = c;
                *outSlot = slot;
                *outIndex = k;
                return true;
            }

            /* a slider area: the control after it decides when it is a slider (kind 7 or 8); any other next kind skips this one */
            GuiControl *next = c + 1;
            if (next->type != 7 && next->type != 8)
                continue;
            *outCtrl = ControlContains(d, next, x, y) ? next : c;
            *outSlot = slot;
            *outIndex = k;
            return true;
        }
        return false;
    }
    return false;
}

/* 0x188061E0 (cdecl, ret): see GuiEventHit.hpp. arg0 x, arg1 y, arg2 the out record pointer. */
bool GuiEventHit::FindOpenedDialogAt(int32_t x, int32_t y, GuiDialogRecord **outRecord)
{
    *outRecord = nullptr;

    uint8_t *set = GuiSetBase;
    if (set == nullptr)
        return false;

    for (int32_t slot = kOpenSlots - 1; slot >= 0; --slot) {
        int32_t opened = OpenedDialogs[static_cast<uint32_t>(slot)];
        if (opened == 0)
            continue;
        GuiDialogRecord *d = RecordOfOpened(set, opened);
        if (DialogContains(d, x, y)) {
            *outRecord = d;
            return true;
        }
    }
    return false;
}

/* 0x18806260 (cdecl, ret): see GuiEventHit.hpp. arg0 x, arg1 y. The original reserves 0x2D4 bytes; the owner block is 0x2D0. */
bool GuiEventHit::OwnerMaskHit(int32_t x, int32_t y)
{
    uint8_t *set = GuiSetBase;
    if (set == nullptr)
        return false;

    /* the open slots from 0 up to 13 (ascending, the opposite of the two functions above) */
    for (uint32_t slot = 0; slot < kOpenSlots; ++slot) {
        int32_t opened = OpenedDialogs[slot];
        if (opened == 0)
            continue;
        GuiDialogRecord *d = RecordOfOpened(set, opened);
        if (!DialogContains(d, x, y))
            continue;

        if ((DialogFlags(d) & 0x02) != 0)
            return true;

        /* the owner image: out.image is read after the lookup; it is zeroed first (the original leaves it as the stack had it) */
        OwnerMaskBlock out = {};
        LookupOwnerMask(d->ownerKey, &out);
        if (out.image == 0) {
            GUI_BBSupportTracePrintF(0, "GUI ENGINE: Can't get source data from gfx manager for mask test.");
            GUI_EndWriteToSurface(GuiHandle, d->id);
            return false;
        }

        /* the mask byte: image + 0xC + (y - top) * width + (x - left), as 32-bit arithmetic like the original */
        uint32_t offset = static_cast<uint32_t>(y - d->y) * d->w + static_cast<uint32_t>(x - d->x);
        const uint8_t *mask = reinterpret_cast<const uint8_t *>(uintptr_t(out.image) + 0x0C + offset);
        return *mask != 0;
    }
    return false;
}

/* 0x18806720 (cdecl, ret): see GuiEventHit.hpp. arg0 s, arg1 n. */
bool GuiEventHit::RemoveCharAt(char *s, int32_t n)
{
    if (n < 0)
        return false;
    /* the length is unsigned in the listing (jae); (size_t)-1 from an invalid sequence passes this test */
    size_t mbLenU = GUI_mbstrlen(s);
    if (static_cast<uint32_t>(n) >= static_cast<uint32_t>(mbLenU))
        return false;
    int32_t mbLen = static_cast<int32_t>(mbLenU);

    const char *scratch = kEmptyText;
    char buf[kTextBuffer];
    const char *rest;
    char *end;
    if (n > 0) {
        GUI_mbsncpy(buf, s, static_cast<size_t>(n));
        rest = GUI_mbsninc(s, static_cast<size_t>(n + 1));
        end = GUI_mbsninc(buf, static_cast<size_t>(n));
    } else {
        /* n == 0: the scratch text is copied first; the tail below overwrites it */
        GUI_mbscpy(buf, scratch);
        rest = GUI_mbsninc(s, 1);
        end = buf;
    }

    /* the rest after character n, or the scratch text when character n was the last one */
    const char *tail = (mbLen > n + 1) ? rest : scratch;
    GUI_mbscpy(end, tail);
    GUI_mbscpy(s, buf);
    return true;
}

/* 0x18806800 (cdecl, ret): see GuiEventHit.hpp. arg0 s, arg1 maxLen, arg2 n, arg3 c (the low byte is the character). */
bool GuiEventHit::InsertCharAt(char *s, int32_t maxLen, int32_t n, int32_t c)
{
    /* the byte length of s (repne scasb in the original: the bytes before the NUL) */
    int32_t byteLen = 0;
    while (s[byteLen] != '\0')
        ++byteLen;
    if (byteLen >= maxLen)
        return false;
    if (n < 0)
        return false;

    /* inc eax; cmp esi, eax; jae: the bound is the unsigned length + 1 (it wraps to 0 for (size_t)-1) */
    size_t mbLenU = GUI_mbstrlen(s);
    if (static_cast<uint32_t>(n) >= static_cast<uint32_t>(mbLenU) + 1u)
        return false;
    int32_t mbLen = static_cast<int32_t>(mbLenU);

    const char *scratch = kEmptyText;
    char buf[kTextBuffer];
    const char *tail = s;
    char *dst;
    if (n > 0) {
        GUI_mbsncpy(buf, s, static_cast<size_t>(n));
        tail = GUI_mbsninc(s, static_cast<size_t>(n));
        dst = GUI_mbsninc(buf, static_cast<size_t>(n));
    } else {
        /* n == 0: the scratch text is copied first; the character below overwrites it */
        GUI_mbscpy(buf, scratch);
        dst = buf;
    }

    /* the character as a one-character string (the byte, then NUL) */
    char one[2];
    one[0] = static_cast<char>(c & 0xFF);
    one[1] = '\0';
    GUI_mbscpy(dst, one);

    /* the text after the inserted character: the tail of s, or the scratch text at the end of s */
    char *after = GUI_mbsninc(dst, 1);
    const char *src = (mbLen <= n) ? scratch : tail;
    GUI_mbscpy(after, src);
    GUI_mbscpy(s, buf);
    return true;
}

/* helper of OwnerMaskHit (0x18806260): the flags byte of the dialog record at +0x0E. Not a GuiDialogRecord field yet (guess). */
uint8_t GuiEventHit::DialogFlags(const GuiDialogRecord *d)
{
    return *(reinterpret_cast<const uint8_t *>(d) + 0x0E);
}

} /* namespace engine::guiengine */

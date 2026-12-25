/* GuiRenderControl.cpp - the control draw function (0x188040E0) of GuiEngine2.dll, transcribed from the listing.
 *
 * Frame of the original (S = esp after the prologue, arguments read above the frame): arg0 dst (edi), arg1 stride (ebx),
 * arg2 surfW, arg3 surfH, arg4 ctrl (ebp). The owner out block is at S+0x20 (image), S+0x24 (palette). Every blit and fill
 * helper is cdecl and the caller pops its arguments (the originals push them, call, and add esp).
 *
 * Flow (addresses of the listing):
 *   0x188040E0  kind 9 (owner image): return false, no trace.
 *   owner slot 0 (thiscall, out, dialog->ownerKey); image or palette null: trace 0x1880B1D4, false.
 *   kinds 7 and 8 skip the background; the others draw it (dialog flags +0xE, bit 0 and bit 1):
 *     bit 0 clear: CopyRows(image + 0xC, dialog->w, x, y, w, h, dst, stride, x, y, palette)
 *     bit 0 set, bit 1 clear: the same with a copy of the palette, entries 0 and 1 = 0x1F
 *     bit 0 and bit 1 set: FillCheckeredRows(dst, stride, x, y, w, h, 0, 0x1F)
 *   the kind switch (0x18804800 / 0x188047F8): kinds above 0x12, 4, 14 and 15 and hidden controls (flags & 8) go to the
 *     caret tail (0x1880476B); kind 0xA is the bar (0x18804280); the rest is the image path (0x18804489).
 */
#include <stddef.h>
#include <stdint.h>
#include "engine/guiengine/GuiRenderControl.hpp"
#include "engine/guiengine/blit/GuiBlitA.hpp"
#include "engine/guiengine/blit/GuiBlitB.hpp"
#include "engine/guiengine/blit/GuiBlitC.hpp"
#include "engine/guiengine/blit/PaletteBlit.hpp"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiEngineLookup.hpp"
#include "engine/guiengine/GuiImports.hpp"

namespace engine::guiengine {

namespace {

/* owner lookup of the owner object (slot 0, thiscall: out, key) and the second slot (slot 1, thiscall: out, key, 0). The
 * first argument is the owner (ecx); the callee pops its stack arguments. */
typedef void (CC_THISCALL *OwnerSlot0Fn)(void *owner, GuiRenderControl::OwnerImageBlock *out, uint32_t key);
typedef void (CC_THISCALL *OwnerSlot1Fn)(void *owner, GuiRenderControl::OwnerImageBlock *out, uint32_t key, uint32_t zero);

/* the float constants of the listing: 0.01 (0x188091D8), 0.5 (0x188091D4), 16.0 (0x1880992C) */
float ScaleConstant()
{
    return *reinterpret_cast<const float *>(uintptr_t(0x188091D8));
}
float HalfConstant()
{
    return *reinterpret_cast<const float *>(uintptr_t(0x188091D4));
}
float SixteenConstant()
{
    return *reinterpret_cast<const float *>(uintptr_t(0x1880992C));
}

/* a pointer as the 32-bit stack value the originals push */
int32_t Addr(const void *p)
{
    return static_cast<int32_t>(reinterpret_cast<uintptr_t>(p));
}

/* BB_Support trace, category 0, with the message at the given address of the DLL */
void Trace(uintptr_t message)
{
    GUI_BBSupportTracePrintF(0, reinterpret_cast<const char *>(message));
}

} /* namespace */

/* 0x188040E0 (cdecl, plain ret): see GuiRenderControl.hpp */
bool CC_CDECL GuiRenderControl::Draw(uint8_t *dst, int32_t stride, int32_t surfW, int32_t surfH, GuiControl *ctrl)
{
    /* 0x188040E5 .. 0x188040F5: kind 9 returns false at once */
    if (ctrl->type == 9)
        return false;

    /* 0x188040FB .. 0x18804125: the dialog of the control (set + offset at set + 0x10 + dialogIndex * 4) and the owner lookup
     * with the dialog's owner key (dialog + 0xA) */
    GuiDialogRecord *dialog = OwnerDialogOf(ctrl);
    OwnerImageBlock out = {};
    void *owner = GuiOwner();
    void **vtable = *static_cast<void ***>(owner);
    reinterpret_cast<OwnerSlot0Fn>(vtable[0])(owner, &out, dialog->ownerKey);

    uint8_t *image = reinterpret_cast<uint8_t *>(uintptr_t(out.image));
    const uint16_t *palette = reinterpret_cast<const uint16_t *>(uintptr_t(out.palette));
    /* 0x1880412D .. 0x18804139: no image or no palette: trace 0x1880B1D4, false */
    if (image == nullptr || palette == nullptr) {
        Trace(0x1880B1D4);
        return false;
    }

    /* 0x1880413F .. 0x18804238: the background, all kinds but 7 and 8 */
    if (ctrl->type != 7 && ctrl->type != 8)
        DrawBackground(dst, stride, ctrl, dialog, image, palette);

    /* 0x1880423F .. 0x18804255: the kind switch */
    const bool hidden = (ctrl->flags & 8) != 0;
    if (ctrl->type > 0x12 || ctrl->type == 4 || ctrl->type == 14 || ctrl->type == 15 || hidden)
        return DrawCaret(dst, stride, ctrl);
    if (ctrl->type == 0xA)
        return DrawBar(dst, stride, ctrl);
    return DrawImage(dst, stride, surfW, surfH, ctrl, &out);
}

/* the background (0x18804169, 0x1880419F, 0x188041FD): see the flow comment above */
void GuiRenderControl::DrawBackground(uint8_t *dst, int32_t stride, const GuiControl *ctrl, const GuiDialogRecord *dialog,
                                      const uint8_t *image, const uint16_t *palette)
{
    const int32_t x = ctrl->x;
    const int32_t y = ctrl->y;
    const int32_t w = ctrl->w;
    const int32_t h = ctrl->h;
    const uint8_t flags = dialog->flags;

    if ((flags & 1) == 0) {
        /* 0x188041FD: the palette itself, source row width = the dialog width (dialog + 6) */
        blit::PaletteBlit::CopyRows(Addr(image + 0xC), dialog->w, x, y, w, h, Addr(dst), stride, x, y, Addr(palette));
        return;
    }
    if ((flags & 2) == 0) {
        /* 0x1880419F: a copy of the palette (512 bytes) with entries 0 and 1 = 0x1F */
        uint16_t local[256];
        __builtin_memcpy(local, palette, sizeof(local));
        local[0] = 0x1F;
        local[1] = 0x1F;
        blit::PaletteBlit::CopyRows(Addr(image + 0xC), dialog->w, x, y, w, h, Addr(dst), stride, x, y, Addr(local));
        return;
    }
    /* 0x18804169: bit 0 and bit 1: checkered fill, colours 0 and 0x1F */
    blit::GuiBlitC::FillCheckeredRows(Addr(dst), stride, x, y, w, h, 0, 0x1F);
}

/* 0x18804280 .. 0x18804481 (kind 0xA), then the frame of 0x188043C2 .. 0x1880447C: always true */
bool GuiRenderControl::DrawBar(uint8_t *dst, int32_t stride, const GuiControl *ctrl)
{
    const int32_t x = ctrl->x;
    const int32_t y = ctrl->y;
    const int32_t w = ctrl->w;
    const int32_t h = ctrl->h;
    const int32_t value = ctrl->value; /* signed byte */

    /* the top of the fill: bottom - (int)((h - 2) * 0.01 * value + 0.5), in the x87 order of the listing (53-bit double) */
    const int32_t bottom = y + h - 1;
    double scaled = static_cast<double>(h - 2) * static_cast<double>(ScaleConstant());
    scaled = scaled * static_cast<double>(value);
    scaled = scaled + static_cast<double>(HalfConstant());
    const int32_t top = bottom - static_cast<int32_t>(scaled);

    /* the column step: 16.0 / (w - 2), stored as a float (fstp dword) */
    const float step = static_cast<float>(static_cast<double>(SixteenConstant()) / static_cast<double>(w - 2));
    float acc = 0.0f;

    /* 0x188042EC: value > 0: columns x + 1 .. x + w - 2, rows top .. bottom with ShadeTableB */
    if (value > 0) {
        for (int32_t col = x + 1; col < x + w - 1; ++col) {
            const uint16_t colour = ShadeTableB()[static_cast<int32_t>(acc)];
            blit::GuiBlitC::FillColumnSpan(Addr(dst), stride, col, top, bottom, colour);
            acc = static_cast<float>(static_cast<double>(step) + static_cast<double>(acc));
        }
    }

    /* 0x18804351: the accumulator restarts; value < 100 (signed): rows y + 1 .. top with ShadeTableA */
    acc = 0.0f;
    if (value < 100) {
        for (int32_t col = x + 1; col < x + w - 1; ++col) {
            const uint16_t colour = ShadeTableA()[static_cast<int32_t>(acc)];
            blit::GuiBlitC::FillColumnSpan(Addr(dst), stride, col, y + 1, top, colour);
            acc = static_cast<float>(static_cast<double>(step) + static_cast<double>(acc));
        }
    }

    /* 0x188043C2 .. 0x1880447C: the frame: left column (x, y .. bottom) and top row (y, x .. right) with 0x18811B24;
     * right column (right, y .. bottom) and bottom row (bottom, x .. right) with 0x18811BC0. Words of the dwords. */
    const int32_t right = x + w - 1;
    const uint16_t frameB = static_cast<uint16_t>(ShadeColourB());
    const uint16_t frameA = static_cast<uint16_t>(ShadeColourA());
    blit::GuiBlitC::FillColumnSpan(Addr(dst), stride, x, y, bottom, frameB);
    blit::GuiBlitC::FillColumnSpan(Addr(dst), stride, right, y, bottom, frameA);
    blit::GuiBlitC::FillRowSpan(Addr(dst), stride, x, y, right, frameB);
    blit::GuiBlitC::FillRowSpan(Addr(dst), stride, x, bottom, right, frameA);
    return true;
}

/* 0x18804489 .. 0x1880476A: every other kind. Returns the caret tail result (true), or false after a trace. */
bool GuiRenderControl::DrawImage(uint8_t *dst, int32_t stride, int32_t surfW, int32_t surfH, GuiControl *ctrl,
                                 OwnerImageBlock *out)
{
    /* 0x18804489 .. 0x188044CC: value -10 (0xF6): slot 1 with image + 1 (image < 8, unsigned), else out.image = 0 and trace */
    void *owner = GuiOwner();
    void **vtable = *static_cast<void ***>(owner);
    if (ctrl->value == static_cast<int8_t>(0xF6)) {
        if (ctrl->image < 8) {
            reinterpret_cast<OwnerSlot1Fn>(vtable[1])(owner, out, static_cast<uint32_t>(ctrl->image) + 1, 0);
        } else {
            out->image = 0;
            Trace(0x1880B2D4);
        }
    } else {
        /* 0x188044CE .. 0x188044F1: slot 0 with image2 when flags bit 0 is set, else image */
        const uint32_t key = (ctrl->flags & 1) ? ctrl->image2 : ctrl->image;
        reinterpret_cast<OwnerSlot0Fn>(vtable[0])(owner, out, key);
    }

    /* 0x188044F1 .. 0x188044FD: no image: trace 0x1880B2A4, false */
    uint8_t *image = reinterpret_cast<uint8_t *>(uintptr_t(out->image));
    if (image == nullptr) {
        Trace(0x1880B2A4);
        return false;
    }

    /* 0x18804507 .. 0x1880453B: the control must end inside the surface (signed): y + h > surfH or x + w > surfW */
    const int32_t x = ctrl->x;
    const int32_t y = ctrl->y;
    const int32_t w = ctrl->w;
    const int32_t h = ctrl->h;
    if (y + h > surfH || x + w > surfW) {
        Trace(0x1880B200);
        return false;
    }

    /* 0x18804541: image byte + 8 with mask 0x20 set: no blit, the caret tail only */
    if (image[8] & 0x20)
        return DrawCaret(dst, stride, ctrl);

    /* 0x1880454B .. 0x1880455D: no palette: trace 0x1880B270, false */
    const uint16_t *palette = reinterpret_cast<const uint16_t *>(uintptr_t(out->palette));
    if (palette == nullptr) {
        Trace(0x1880B270);
        return false;
    }

    /* 0x18804564 .. 0x18804583: the gfx mode must be 1 for the 555 blitters; the image size must equal the control size */
    const bool mode1 = GUI_GetGfxMode(GuiHandle()) == 1;
    const uint16_t imageW = *reinterpret_cast<const uint16_t *>(image);
    const uint16_t imageH = *reinterpret_cast<const uint16_t *>(image + 2);
    if (imageW != ctrl->w || imageH != ctrl->h) {
        GUI_BBSupportTracePrintF(0, reinterpret_cast<const char *>(uintptr_t(0x1880B230)),
                                 static_cast<int32_t>(ctrl->id));
        return false;
    }

    /* 0x18804591 .. 0x18804704: the blit. The source is image + 0xC, the destination dst + y * stride + 2 * x. */
    const uint8_t *src = image + 0xC;
    uint8_t *pos = dst + y * stride + 2 * x;
    const uint8_t flags = ctrl->flags;
    if (flags & 2) {
        /* 0x18801810 (mode 1) or 0x188019F0 */
        if (mode1)
            blit::GuiBlitA::RleRemapRgb555(Addr(palette), src, reinterpret_cast<uint16_t *>(pos), stride, w, h);
        else
            blit::GuiBlitA::RleRemapRgb565(Addr(palette), src, reinterpret_cast<uint16_t *>(pos), stride, w, h);
    } else if (flags & 4) {
        /* 0x18801BD0 (mode 1) or 0x18801DA0 */
        if (mode1)
            blit::GuiBlitB::BlitRle555Grey(palette, src, reinterpret_cast<uint16_t *>(pos), stride, w, h);
        else
            blit::GuiBlitB::BlitRle565Grey(palette, src, reinterpret_cast<uint16_t *>(pos), stride, w, h);
    } else {
        /* 0x18801670 */
        blit::GuiBlitA::RlePalette(Addr(palette), src, reinterpret_cast<uint16_t *>(pos), stride, w, h);
    }
    return DrawCaret(dst, stride, ctrl);
}

/* 0x1880476B .. 0x188047D9 (and the blit path 0x188045D9 .. 0x1880463A): the caret. When flags & 0xC0 == 0xC0, the widths of
 * the characters wrapSkip .. charCount - 1 are summed and a column is drawn at sum + 2 from the control's pixel (0xFFFF). */
bool GuiRenderControl::DrawCaret(uint8_t *dst, int32_t stride, const GuiControl *ctrl)
{
    if ((ctrl->flags & 0xC0) == 0xC0) {
        int32_t sum = 0;
        for (int32_t i = ctrl->wrapSkip; i < ctrl->charCount; ++i)
            sum += CharWidths()[i];
        uint8_t *base = dst + ctrl->y * stride + 2 * ctrl->x;
        blit::GuiBlitC::FillColumnSpan(Addr(base), stride, sum + 2, 0, ctrl->h - 1, 0xFFFF);
    }
    return true;
}

} /* namespace engine::guiengine */

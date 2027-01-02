/* GuiRenderDialog.cpp - Render (0x18803C70) and DrawControlText (0x18804820) of GuiEngine2.dll, transcribed from the listing.
 *
 * Frame notes (the originals keep their locals on the stack; the ones that matter here):
 *  - the owner block (0x2D0 bytes: image at +0, palette at +4) and the palette copy (512 bytes) are locals of Render;
 *  - the text rect of DrawControlText is {left, top, right, bottom}; the shadow step adds the shadow offset to all four
 *    sides before the first DrawText and subtracts it again after it.
 * Calls that are not in this file: 0x188040E0 (GuiRenderControl::Draw), blit::PaletteBlit::CopyRows (0x18802150),
 * blit::GuiBlitC::FillDitheredRows (0x188023D0) and the GfxEngine / MSVCRT imports of GuiImports.hpp. */
#include "engine/guiengine/GuiEngineConstants.hpp"
#include "engine/guiengine/GuiRenderControl.hpp"
#include <stddef.h>
#include <stdint.h>
#include <windows.h>
#include "engine/guiengine/GuiRenderDialog.hpp"
#include "engine/guiengine/TooltipWidget.hpp"
#include "engine/guiengine/blit/GuiBlitC.hpp"
#include "engine/guiengine/blit/PaletteBlit.hpp"
#include "engine/guiengine/GuiControl.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/GuiEngineLookup.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiImports.hpp"
#include "resources/CGfxManager.hpp"
#include "util/BoundedText.hpp"

namespace engine::guiengine {

namespace {

/* the owner block of the owner lookup: 0x2D0 bytes; image at +0 and palette at +4 (the lookup fills more than those two) */
struct OwnerImageRef {
    uint32_t image;   /* out[0]: the owner image block (OwnerImageHeader), 0 when the owner has none */
    uint32_t palette; /* out[1]: the 256-entry palette of the image (512 bytes) */
    uint8_t rest[0x2D0 - 8];
};
static_assert(sizeof(OwnerImageRef) == 0x2D0, "OwnerImageRef is 0x2D0 bytes");

/* the head of the owner image block: the size and the flags of the image, then its pixels at +0xC (one byte per pixel) */
struct OwnerImageHeader {
    uint16_t width;   /* +0 */
    uint16_t height;  /* +2 */
    uint32_t pad4;    /* +4 */
    uint8_t flags8;   /* +8: bit 0x20 must be set to draw the image */
    uint8_t pad9[3];
    uint8_t data[1];  /* +0xC: the palette indices */
};
static_assert(offsetof(OwnerImageHeader, flags8) == 0x8, "flags8 at +8");
static_assert(offsetof(OwnerImageHeader, data) == 0xC, "data at +0xC");

/* 0x188040E0: the draw of one dirty control into the surface */
void DrawDirtyControl(uint16_t *pixels, uint32_t pitch, uint32_t w, uint32_t h, GuiControl *ctrl)
{
    GuiRenderControl::Draw(reinterpret_cast<uint8_t *>(pixels), static_cast<int32_t>(pitch), static_cast<int32_t>(w),
                           static_cast<int32_t>(h), ctrl);
}

/* the switch of Render after a control draw and before the text pass: index = type - 4 (0..0x11), byte map at 0x188040B0 (loop
 * one) and 0x188040CC (loop two, the same values). Loop one: 0 keeps the dirty flag, 1 clears it (also every out-of-range type).
 * Loop two: 0 draws text (the DC and 0x18804820), 1 skips the control (also every out-of-range type). */
const uint8_t kSwitchMap[0x12] = {0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 0, 0, 0};

/* the messages of the trace (BB_Support) */
void Trace(const char *message)
{
    GUI_BBSupportTracePrintF(0, message);
}

void *BeginWrite(void *gfx, uint16_t surface, uint32_t *pitch)
{
    return GUI_BeginWriteToSurface(gfx, surface, pitch);
}

void LookupOwnerImage(uint16_t key, OwnerImageRef *out)
{
    GuiOwner->GetGuiImage(reinterpret_cast<uintptr_t *>(out), key); /* slot 0 */
}

/* one 0x54-byte text style record of the fonts: kTextStyles[font] */
class TextStyle {
public:
    explicit TextStyle(uint32_t font)
        : base_(kTextStyles[font])
    {
    }
    uint32_t Colour() const { return Read32(0x0C); }     /* 0x188092FC: text colour, 0x00BBGGRR-style RGB as read by 0x18804820 */
    int32_t ShadowX() const { return Read32(0x10); }     /* 0x18809300 */
    int32_t ShadowY() const { return Read32(0x14); }     /* 0x18809304 */
    int32_t AltX() const { return Read32(0x18); }        /* 0x18809308: offset of the text when the control has flag 1 */
    int32_t AltY() const { return Read32(0x1C); }        /* 0x1880930C */
    uint8_t ShadowFlag() const { return base_[0x21]; }   /* 0x18809311: non-zero draws the shadow pass */

private:
    uint32_t Read32(uint32_t offset) const
    {
        uint32_t v;
        const uint8_t *p = base_ + offset;
        v = uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
        return v;
    }
    const uint8_t *base_;
};

} /* namespace */

/* 0x18803C70 (cdecl, one argument, ret). For each open dialog (OpenedDialog slots 0..13, the value is the dialog index + 1):
 * the dialog `dialog` (or every one when it is -1 and RedrawFlag is set) gets its fill and its owner image (or the dither
 * when the dialog has flag 2); then each control with its dirty flag set is drawn by 0x188040E0 and, on a second pass,
 * the text controls are drawn by 0x18804820 in the DC of the surface. RedrawFlag is cleared when every slot was visited. */
void CC_CDECL GuiRenderDialog::Render(int32_t dialog)
{
    if (dialog == -1 && RedrawFlag == 0)
        return;
    if (GuiSetBase == nullptr || GuiHandle == nullptr || GuiOwner == nullptr)
        return;

    void *gfx = GuiHandle;
    for (uint32_t slot = 0; slot < kDialogCount; ++slot) {
        int32_t open = OpenedDialogs[slot];
        if (open == 0)
            continue;

        /* the dialog record: set + the dword at set + 0x10 + (open - 1) * 4 */
        uint8_t *set = GuiSetBase;
        GuiDialogRecord *dlg = reinterpret_cast<GuiDialogRecord *>(
            set + *reinterpret_cast<int32_t *>(set + 0xC + uint32_t(open) * 4u));

        bool target = (dialog == int32_t(slot));
        bool writing = false; /* the surface is open for writing (the original keeps it in a frame byte) */
        void *pixels = nullptr;
        uint32_t pitch = 0;

        if (target) {
            GUI_SolidColorFillGuiSurface(gfx, dlg->id, 0, 0, 0xFF);

            if ((dlg->flags & 2) != 0) {
                /* dither of the whole dialog in black; the surface stays open for the controls (0x18803D62) */
                pixels = BeginWrite(gfx, dlg->id, &pitch);
                if (pixels == nullptr)
                    return;
                blit::GuiBlitC::FillDitheredRows(static_cast<int32_t>(uintptr_t(pixels)), static_cast<int32_t>(pitch), 0, 0,
                                           dlg->w, dlg->h, 0);
                writing = true;
            } else {
                /* the owner image of the dialog, copied into the surface */
                OwnerImageRef ref;
                LookupOwnerImage(dlg->ownerKey, &ref);
                if (ref.image == 0) {
                    Trace(kMsgNoSourceDataGfxManager); /* background gfx of the owner not accessible */
                    return;
                }
                OwnerImageHeader *img = reinterpret_cast<OwnerImageHeader *>(uintptr_t(ref.image));
                if (dlg->w > img->width) {
                    Trace(kMsgBackgroundGfxGreaterThanDialog);
                    return;
                }
                if (dlg->h > img->height) {
                    Trace(kMsgBackgroundGfxGreaterThanDialog);
                    return;
                }
                if ((img->flags8 & 0x20) == 0) {
                    Trace(kMsgDialogPackedIllegal);
                    return;
                }
                pixels = BeginWrite(gfx, dlg->id, &pitch);
                if (pixels == nullptr)
                    return;
                writing = true;

                uint32_t palette = ref.palette;
                uint32_t localPalette[0x80];
                if ((dlg->flags & 1) != 0) {
                    /* the palette is copied to the frame, and entries 0 and 1 are set to 0x001F */
                    const uint32_t *src = reinterpret_cast<const uint32_t *>(uintptr_t(ref.palette));
                    for (uint32_t i = 0; i < 0x80; ++i)
                        localPalette[i] = src[i];
                    uint16_t *words = reinterpret_cast<uint16_t *>(localPalette);
                    words[0] = 0x1F;
                    words[1] = 0x1F;
                    palette = static_cast<uint32_t>(uintptr_t(localPalette));
                }
                blit::PaletteBlit::CopyRows(static_cast<int32_t>(uintptr_t(img) + 0xC), img->width, 0, 0, img->width, img->height,
                                      static_cast<int32_t>(uintptr_t(pixels)), static_cast<int32_t>(pitch), 0, 0,
                                      static_cast<int32_t>(palette));
            }
        }

        /* first pass: the dirty controls are drawn; the target dialog marks them all dirty first */
        GuiControl *ctrls = dlg->Controls();
        for (uint32_t k = 0; k < dlg->controlCount; ++k) {
            GuiControl *c = &ctrls[k];
            if (target) {
                c->dirty = 1;
                c->flags = static_cast<uint8_t>(c->flags & 0xFD);
            }
            if (c->dirty == 0)
                continue;
            if (!writing) {
                pixels = BeginWrite(gfx, dlg->id, &pitch);
                if (pixels == nullptr)
                    return;
                writing = true;
            }
            DrawDirtyControl(static_cast<uint16_t *>(pixels), pitch, dlg->w, dlg->h, c);

            uint32_t idx = uint32_t(c->type) - 4u;
            if (idx > 0x11 || kSwitchMap[idx] == 1)
                c->dirty = 0;
        }
        if (writing) {
            if (target)
                DrawExtraFigure(static_cast<uint16_t *>(pixels), pitch, *dlg, open - 1);
            GUI_EndWriteToSurface(gfx, dlg->id);
            writing = false;
        }

        /* second pass: the text of the dirty text controls, in the DC of the surface */
        HDC dc = nullptr;
        GuiControl *c = ctrls;
        for (uint32_t k = 0; k < dlg->controlCount; ++k) {
            bool advance = true;
            if (c->dirty != 0) {
                uint32_t idx = uint32_t(c->type) - 4u;
                if (idx <= 0x11 && kSwitchMap[idx] == 0) {
                    if (!writing) {
                        if (!GUI_GetGuiSurfaceDC(gfx, dlg->id, &dc)) {
                            Trace(kMsgNoTextDC); /* the surface has no DC */
                            advance = false;   /* the original skips the pointer step here too */
                        } else {
                            SetBkMode(dc, TRANSPARENT);
                            writing = true;
                        }
                    }
                    if (advance) {
                        DrawControlText(dc, c);
                        c->dirty = 0;
                    }
                }
            }
            if (advance)
                ++c;
        }
        if (writing) {
            if (target)
                DrawExtraCount(dc, open - 1);
            GUI_ReleaseGuiSurfaceDC(gfx, dlg->id, dc);
        }
    }

    RedrawFlag = 0;
}

/* 0x18804820 (cdecl, two arguments: dc, ctrl; ret). Text of one control, as the listing: the text is the text slot, the
 * fixed texts of kinds 0x0E and 0x0F, or the text pointer of kind 0x15; edit kinds (5 and 0x14) skip wrapSkip characters
 * and, with the password flag 0x80, show stars. The rect is the control rect shifted by 2 on the sides for every kind but
 * 0x0E; flag 1 adds the alternate offset, and a non-zero shadow flag draws a black copy first at the shadow offset. The
 * format is kTextFormats[FontVariantFlag + 2 * pad20]. Colour flag 4 darkens the colour by 0.6 per channel. */
bool CC_CDECL GuiRenderDialog::DrawControlText(HDC dc, GuiControl *ctrl)
{
    if ((ctrl->flags & 8) != 0)
        return false;

    int32_t slot = ctrl->textSlot;
    const char *slotText = TextPool + slot * kTextSlotBytes;
    const char *textPtr = slotText;
    uint8_t type = ctrl->type;

    if (type == 0x0E) {
        textPtr = PlainTooltip.text;
    } else if (type == 0x0F) {
        textPtr = ExtTooltip.text;
    } else if (type == 0x15) {
        if (ctrl->text == 0)
            return false;
        textPtr = reinterpret_cast<const char *>(uintptr_t(ctrl->text));
    } else {
        if (slot < 0)
            return false;
        if (*slotText == '\0')
            return false;
        if (TextSlotUsed[slot] == 0)
            return false;
    }

    char passwordBuf[0x78];
    if (type == 5 || type == 0x14) {
        textPtr = GUI_mbsninc(textPtr, ctrl->wrapSkip);
        if ((static_cast<uint8_t>(ctrl->editFlags) & 0x80) != 0) {
            util::CopyText(passwordBuf, textPtr);
            size_t n = GUI_mbstrlen(passwordBuf);
            textPtr = GUI_mbsnset(passwordBuf, 0x2A, n);
        }
    }

    int32_t len = static_cast<int32_t>(GUI_mbstrlen(textPtr));

    uint32_t font = ctrl->font;
    if (font >= kFontCount)
        font = 0;
    HGDIOBJ oldFont = SelectObject(dc, static_cast<HGDIOBJ>(FontHandles[font]));

    int32_t value = ctrl->value;
    RECT rect;
    rect.left = ctrl->x;
    rect.top = ctrl->y + value;
    rect.right = ctrl->x + ctrl->w;
    rect.bottom = ctrl->h + ctrl->y + value;
    if (type != 0x0E) {
        rect.left += 2;
        rect.right -= 2;
    }

    TextStyle style(font);
    if ((ctrl->flags & 1) != 0) {
        int32_t dx = style.AltX();
        int32_t dy = style.AltY();
        rect.left += dx;
        rect.top += dy;
        rect.right += dx;
        rect.bottom += dy;
    }

    int32_t format = kTextFormats[FontVariantFlag + 2 * ctrl->pad20];

    if (style.ShadowFlag() != 0) {
        int32_t sx = style.ShadowX();
        int32_t sy = style.ShadowY();
        rect.left += sx;
        rect.top += sy;
        rect.right += sx;
        rect.bottom += sy;
        SetTextColor(dc, 0);
        DrawTextA(dc, textPtr, len, &rect, static_cast<UINT>(format));
        rect.left -= sx;
        rect.right -= sx;
        rect.top -= sy;
        rect.bottom -= sy;
    }

    uint32_t colour = style.Colour();
    if ((ctrl->flags & 4) != 0) {
        /* each channel times 0.6 (kSixTenths), truncated, then packed as R << 16 | G << 8 | B */
        double k = static_cast<double>(kSixTenths);
        uint32_t r = (colour >> 16) & 0xFF;
        uint32_t g = (colour >> 8) & 0xFF;
        uint32_t b = colour & 0xFF;
        uint32_t packed = static_cast<uint32_t>(static_cast<int32_t>(double(r) * k)) << 16;
        packed += static_cast<uint32_t>(static_cast<int32_t>(double(g) * k)) << 8;
        packed += static_cast<uint32_t>(static_cast<int32_t>(double(b) * k));
        colour = packed;
    }
    SetTextColor(dc, colour);
    DrawTextA(dc, textPtr, len, &rect, static_cast<UINT>(format));

    SelectObject(dc, oldFont);
    return true;
}

void GuiRenderDialog::SetExtraFigure(int32_t dialog, const GuiExtraFigure &figure)
{
    const bool changed = dialog != s_extraDialog || figure.count != s_extraFigure.count || figure.value != s_extraFigure.value;
    s_extraDialog = dialog;
    s_extraFigure = figure;
    if (!changed)
        return;
    /* Render takes the record id of an open dialog, the table holds the dialog number + 1 */
    for (uint32_t slot = 0; slot < kDialogCount; ++slot) {
        if (OpenedDialogs[slot] == dialog + 1)
            Render(static_cast<int32_t>(slot));
    }
}

void GuiRenderDialog::DrawExtraFigure(uint16_t *pixels, uint32_t pitch, const GuiDialogRecord &dialog, int32_t number)
{
    const GuiExtraFigure &figure = s_extraFigure;
    if (number != s_extraDialog || figure.count <= 0 || figure.x + figure.width > dialog.w ||
        figure.y + figure.height > dialog.h)
        return;
    for (int32_t row = 0; row < figure.height; ++row) {
        uint16_t *to = reinterpret_cast<uint16_t *>(reinterpret_cast<uint8_t *>(pixels) + (figure.y + row) * pitch) + figure.x;
        for (int32_t column = 0; column < figure.width; ++column) {
            const uint16_t colour = figure.pixels[row * figure.width + column];
            if (colour != 0)
                to[column] = colour;
        }
    }
    if (const GuiControl *bar = FindControl(number, figure.barControl)) {
        GuiControl copy = *bar;
        copy.x = static_cast<uint16_t>(copy.x + figure.shiftX);
        copy.flags = static_cast<uint8_t>(copy.flags & ~8);
        copy.value = static_cast<int8_t>(figure.value);
        DrawDirtyControl(pixels, pitch, dialog.w, dialog.h, &copy);
    }
}

void GuiRenderDialog::DrawExtraCount(HDC dc, int32_t number)
{
    if (number != s_extraDialog || s_extraFigure.count <= 0)
        return;
    const GuiControl *count = FindControl(number, s_extraFigure.countControl);
    if (count == nullptr)
        return;
    char text[12];
    util::FormatText(text, "%u", s_extraFigure.count);
    /* a copy that shows a text of its own (kind 0x15) */
    GuiControl copy = *count;
    copy.x = static_cast<uint16_t>(copy.x + s_extraFigure.shiftX);
    copy.flags = static_cast<uint8_t>(copy.flags & ~8);
    copy.type = 0x15;
    copy.text = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(text));
    DrawControlText(dc, &copy);
}

} /* namespace engine::guiengine */

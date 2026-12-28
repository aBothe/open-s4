/* GuiTooltipDraw.cpp - the tooltip drawing of GuiEngine2 (0x18807BD0, 0x18808020, 0x18808350) and the record constructors
 * 0x18807B50 and 0x18807B90, transcribed from the listing of GuiEngine2.dll (image base 0x18800000). The stack records
 * are the 0x24-byte DrawItem of the header; their offsets are those of the listing. */
#include "engine/guiengine/GuiRenderDialog.hpp"
#include <string.h>
#include "engine/WinApi.hpp"
#include "engine/guiengine/blit/GuiBlitB.hpp"
#include "engine/guiengine/blit/GuiBlitC.hpp"
#include "engine/guiengine/GuiDialogRecord.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiImports.hpp"
#include "engine/guiengine/GuiTooltipDraw.hpp"
#include "engine/guiengine/TextMetrics.hpp"

namespace engine::guiengine {

namespace {

/* the dialog record at index `index` of the dialog set (the offset of each dialog at set + 0x10 + 4 * i) */
GuiDialogRecord *TooltipDialogAt(int32_t index)
{
    uint8_t *set = GuiSetBase;
    int32_t offset = *reinterpret_cast<int32_t *>(set + 0x10 + index * 4);
    return reinterpret_cast<GuiDialogRecord *>(set + offset);
}

/* the number of dialogs of the set (dword at set + 4) */
int32_t TooltipDialogCount()
{
    return *reinterpret_cast<int32_t *>(GuiSetBase + 4);
}

/* the start address of the surface pixels as the blitters take it (32-bit address) */
int32_t PixelAddress(const uint16_t *pixels)
{
    return static_cast<int32_t>(reinterpret_cast<uintptr_t>(pixels));
}

} /* namespace */

/* 0x18807B50 (thiscall, ret 0, returns this): text cleared (0x12C bytes at +0x08), hasSurface 0, pad149 0, pad144 1,
 * active 1, surfaceId 10, dialogId -1. */
TooltipWidget *TooltipDraw::ConstructPlain(TooltipWidget *self)
{
    memset(self->text, 0, sizeof(self->text));
    self->hasSurface = 0;
    self->suppressed = 0;
    self->pad144[0] = 1;
    self->active = 1;
    self->surfaceId = 10;
    self->dialogId = -1;
    return self;
}

/* 0x18807B90 (thiscall, ret 0, returns this): ConstructPlain (0x18807B50), then the text is cleared again, hasSurface 0,
 * pad149 0, pad144 1, surfaceId 7, controlIndex -1. The active flag stays as ConstructPlain set it. */
TooltipWidget *TooltipDraw::ConstructExt(TooltipWidget *self)
{
    ConstructPlain(self);
    memset(self->text, 0, sizeof(self->text));
    self->hasSurface = 0;
    self->suppressed = 0;
    self->surfaceId = 7;
    self->pad144[0] = 1;
    self->controlIndex = -1;
    return self;
}

TooltipDraw::DrawItem TooltipDraw::MakeItem(uint16_t width, uint16_t height, uint8_t type, uint8_t font, uint8_t mode)
{
    DrawItem item;
    memset(&item, 0, sizeof(item));
    item.left = 2;
    item.top = 2;
    item.width = width;
    item.height = height;
    item.type = type;
    item.font = font;
    item.mode = mode;
    item.dirty = 1;
    return item;
}

/* 0x18804820: the text of the item, drawn by the control text renderer (the item has the layout of a GuiControl) */
void TooltipDraw::RenderItem(HDC dc, DrawItem *item)
{
    GuiRenderDialog::DrawControlText(dc, reinterpret_cast<GuiControl *>(item));
}

/* 0x18807BD0 (thiscall, ret 8). Listing: active 0 -> return true. hasSurface -> ReleaseSurface. gfx null -> false. text empty
 * -> false. Measure the text with font 8 (no skip, no limit). The geometry is x, y + 0x12, right = x + cx + 4, bottom =
 * y + cy + 0x16. Clip the right edge to the output width (shifting x), the left edge to 0 (widening right), and when the bottom
 * is past the output height move the box up by cy + 0x16. Create the surface from the geometry (0 means failure), clear it to
 * (0,0,0xFF), fill the rectangle 0,0 .. cx+3, cy+3 with (0xFF,0xFF,0xB4), draw the outline (colour 0) with the pitch, end the
 * write, get the DC, set the background mode 1, render the text record (kind 0x0E, font 8, mode 4), release the DC, make the
 * surface visible. Each failure traces its message with category 0 and returns false. */
bool TooltipDraw::ShowAt(TooltipWidget *self, int32_t x, int32_t y)
{
    if (self->active == 0)
        return true;
    if (self->hasSurface != 0)
        self->ReleaseSurface();
    void *gfx = GuiHandle;
    if (gfx == nullptr)
        return false;
    if (self->text[0] == 0)
        return false;

    SIZE size = {0, 0};
    TextMetrics::Measure(8, self->text, &size, 0, -1);

    /* the TooltipWidget fields x, y, w, h hold left, top, right and bottom (the GFX surface description) */
    self->x = x;
    self->y = y + 0x12;
    self->w = x + size.cx + 4;
    self->h = y + size.cy + 0x16;

    int32_t outW = GUI_GetOutputWidth(gfx);
    int32_t outH = GUI_GetOutputHeight(gfx);
    if (self->w > outW) {
        int32_t d = self->w - outW;
        self->w = outW;
        self->x -= d;
    }
    if (self->x < 0) {
        int32_t d = -self->x;
        self->w += d;
        self->x = 0;
    }
    if (self->h > outH) {
        int32_t d = size.cy + 0x16;
        self->y -= d;
        self->h -= d;
    }

    if (GUI_CreateGuiSurface(gfx, self->surfaceId, &self->x) == 0) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot create tooltip surface!");
        return false;
    }
    if (!GUI_SolidColorFillGuiSurface(gfx, self->surfaceId, 0, 0, 0xFF)) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot clear tooltip surface!");
        return false;
    }
    if (!GUI_SolidColorFillGuiSurfaceRect(gfx, self->surfaceId, 0xFF, 0xFF, 0xB4, 0, 0, size.cx + 3, size.cy + 3)) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot set tooltip surface!");
        return false;
    }

    uint32_t pitch = 0;
    uint16_t *pixels = GUI_BeginWriteToSurface(gfx, self->surfaceId, &pitch);
    if (pixels == nullptr) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot lock tooltip surface!");
        return false;
    }
    blit::GuiBlitB::FrameRect16(reinterpret_cast<uint8_t *>(pixels), static_cast<int32_t>(pitch), 0, 0, size.cx + 3, size.cy + 3, 0);
    GUI_EndWriteToSurface(gfx, self->surfaceId);

    HDC hdc = nullptr;
    if (!GUI_GetGuiSurfaceDC(gfx, self->surfaceId, &hdc)) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot render text into tooltip surface!");
        return false;
    }
    engine::winapi::gdi32::SetBkMode(hdc, 1);
    DrawItem item = MakeItem(static_cast<uint16_t>(size.cx), static_cast<uint16_t>(size.cy), 0x0E, 8, 4);
    RenderItem(hdc, &item);
    GUI_ReleaseGuiSurfaceDC(gfx, self->surfaceId, hdc);

    if (!GUI_SetVisibilityOfGuiSurface(gfx, self->surfaceId, true)) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Error while set tooltip visible!");
        return false;
    }
    self->hasSurface = 1;
    return true;
}

/* 0x18808020 (thiscall, ret 0). Same start as ShowAt (active, ReleaseSurface, gfx, text). When controlIndex is negative the
 * dialogs are searched from the last one down for the first with flags & 7 == 7; controlIndex is set when one is found. A
 * controlIndex still -1 fails. The geometry comes from the dialog (left, top, left + w, top + h). Clip to the output: right to
 * the width (shifting x), left to 0 (widening right), and the bottom branch of the listing: top -= |bottom|, bottom -= |bottom|
 * (the listing takes the absolute value of the bottom edge itself, which is positive in that branch; kept as it is).
 * Create the surface, clear it to (0,0,0), write the dithered fill 0,0, dialog w x h with colour 0x1F, end the write, get the
 * DC, set mode 1, render the record (kind 0x0F, font 6, mode 6), release the DC, make the surface visible. */
bool TooltipDraw::ShowForDialog(TooltipWidget *self)
{
    if (self->active == 0)
        return true;
    if (self->hasSurface != 0)
        self->ReleaseSurface();
    void *gfx = GuiHandle;
    if (gfx == nullptr)
        return false;
    if (self->text[0] == 0)
        return false;

    if (self->controlIndex < 0) {
        for (int32_t i = TooltipDialogCount() - 1; i >= 0; --i) {
            if ((TooltipDialogAt(i)->flags & 7) == 7) {
                self->controlIndex = i;
                break;
            }
        }
    }
    if (self->controlIndex == -1)
        return false;

    GuiDialogRecord *d = TooltipDialogAt(self->controlIndex);
    self->x = d->x;
    self->y = d->y;
    self->w = d->x + d->w;
    self->h = d->y + d->h;

    int32_t outW = GUI_GetOutputWidth(gfx);
    int32_t outH = GUI_GetOutputHeight(gfx);
    if (self->w > outW) {
        int32_t d2 = self->w - outW;
        self->w = outW;
        self->x -= d2;
    }
    if (self->x < 0) {
        int32_t d2 = -self->x;
        self->w += d2;
        self->x = 0;
    }
    if (self->h > outH) {
        /* as listed: the absolute value of the bottom edge (see the function comment) */
        int32_t a = self->h < 0 ? -self->h : self->h;
        self->y -= a;
        self->h -= a;
    }

    if (GUI_CreateGuiSurface(gfx, self->surfaceId, &self->x) == 0) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot create tooltip surface!");
        return false;
    }
    if (!GUI_SolidColorFillGuiSurface(gfx, self->surfaceId, 0, 0, 0)) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot clear tooltip surface!");
        return false;
    }

    uint32_t pitch = 0;
    uint16_t *pixels = GUI_BeginWriteToSurface(gfx, self->surfaceId, &pitch);
    if (pixels == nullptr) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot lock tooltip surface!");
        return false;
    }
    blit::GuiBlitC::FillDitheredRows(PixelAddress(pixels), static_cast<int32_t>(pitch), 0, 0, d->w, d->h, 0x1F);
    GUI_EndWriteToSurface(gfx, self->surfaceId);

    HDC hdc = nullptr;
    if (!GUI_GetGuiSurfaceDC(gfx, self->surfaceId, &hdc)) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot render text into tooltip surface!");
        return false;
    }
    engine::winapi::gdi32::SetBkMode(hdc, 1);
    DrawItem item = MakeItem(d->w, d->h, 0x0F, 6, 6);
    /* 0x188082A8: only this function insets the text box by two more pixels on each side */
    item.left += 2;
    item.width -= 4;
    RenderItem(hdc, &item);
    GUI_ReleaseGuiSurfaceDC(gfx, self->surfaceId, hdc);

    if (!GUI_SetVisibilityOfGuiSurface(gfx, self->surfaceId, true)) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Error while set tooltip visible!");
        return false;
    }
    self->hasSurface = 1;
    return true;
}

/* 0x18808350 (thiscall, ret 0). active 0 -> true. No surface -> false. gfx null -> false. controlIndex negative -> false.
 * Clear the surface to (0,0,0); write the dithered fill (0,0, dialog w x h, colour 0x1F); end the write; the text empty ->
 * false (after the write, as listed); get the DC, set mode 1, render the record (kind 0x0F, font 6, mode 6), release the DC,
 * make the surface visible. */
bool TooltipDraw::RepaintForDialog(TooltipWidget *self)
{
    if (self->active == 0)
        return true;
    if (self->hasSurface == 0)
        return false;
    void *gfx = GuiHandle;
    if (gfx == nullptr)
        return false;
    if (self->controlIndex < 0)
        return false;

    GuiDialogRecord *d = TooltipDialogAt(self->controlIndex);
    if (!GUI_SolidColorFillGuiSurface(gfx, self->surfaceId, 0, 0, 0)) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot clear tooltip surface!");
        return false;
    }

    uint32_t pitch = 0;
    uint16_t *pixels = GUI_BeginWriteToSurface(gfx, self->surfaceId, &pitch);
    if (pixels == nullptr) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot lock tooltip surface!");
        return false;
    }
    blit::GuiBlitC::FillDitheredRows(PixelAddress(pixels), static_cast<int32_t>(pitch), 0, 0, d->w, d->h, 0x1F);
    GUI_EndWriteToSurface(gfx, self->surfaceId);

    if (self->text[0] == 0)
        return false;

    HDC hdc = nullptr;
    if (!GUI_GetGuiSurfaceDC(gfx, self->surfaceId, &hdc)) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot render text into tooltip surface!");
        return false;
    }
    engine::winapi::gdi32::SetBkMode(hdc, 1);
    DrawItem item = MakeItem(d->w, d->h, 0x0F, 6, 6);
    RenderItem(hdc, &item);
    GUI_ReleaseGuiSurfaceDC(gfx, self->surfaceId, hdc);

    if (!GUI_SetVisibilityOfGuiSurface(gfx, self->surfaceId, true)) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Error while set tooltip visible!");
        return false;
    }
    return true;
}

/* 0x18808020 (thiscall, self in ecx, ret 0; bool in al): the hook thunk of ShowForDialog */
bool CC_THISCALL S4R_TooltipDraw_ShowForDialog(TooltipWidget *self)
{
    bool shown = TooltipDraw::ShowForDialog(self);
    S4R_NO_TAIL_JUMP();
    return shown;
}

} /* namespace engine::guiengine */

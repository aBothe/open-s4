/* RebuiltGuiEngine_Init.cpp - Init of GuiEngine2.dll (IGuiEngine::Init, 0x188075D0: stdcall, this and six arguments, ret 0x1C).
 * Checked against the listing: the jump table at 0x188077FC (14 entries, index = fontKind - 5, unsigned range check), the
 * font templates at 0x18809940 (stride 0x54), the call order, the stores and the early returns.
 * InitShadeTables and OpenDialog are called by name. */
#include "engine/guiengine/GuiFontTemplate.hpp"
#include "engine/guiengine/GuiEngineConstants.hpp"
#include "engine/WinApi.hpp"
#include <stdint.h>
#include "engine/guiengine/RebuiltGuiEngine.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/GuiImports.hpp"
#include "resources/CGfxManager.hpp"

namespace engine::guiengine {

namespace {

/* The switch of Init on fontKind - 5 (jump table at 0x188077FC). Returns the font charset; sets the scale flag (height from the
 * DC), the height offset and the variant flag (0x18811BD4). Index 0..13 are the table entries; other values take the default. */
int32_t ChooseFont(uint32_t index, bool &scale, int32_t &heightOffset, bool &variant)
{
    scale = false;
    heightOffset = 0;
    variant = false;
    switch (index) {
    case 0:  /* 0x1880768F */
    case 6:
    case 8:
        return 0xEE;
    case 1:  /* 0x18807674 */
        scale = true;
        heightOffset = -2;
        return 0x81;
    case 2:  /* 0x1880765C */
        scale = true;
        return 0x88;
    case 7:  /* 0x18807646: also sets 0x18811BD4 */
        scale = true;
        variant = true;
        return 0xB1;
    case 11: /* 0x18807688 */
        return 0xCC;
    case 13: /* 0x18807668 */
        scale = true;
        return 0x80;
    default: /* 3, 4, 5, 9, 10, 12 and every value outside 5..18: charset 0 */
        return 0;
    }
}

} /* namespace */

/* 0x188075D0 (stdcall, this, gfx, mgr, owner, dialog, cb, fontKind; ret 0x1C). Returns false (nothing else written) when gfx,
 * owner or mgr is null. Then: dialog to ignore = -1, event input off, gfx handle stored; the gfx interface version must be
 * 0xE5 (else a trace and false). Then the fonts: a device context is needed (else a trace and false); for each of the 19 font
 * templates the old handle is deleted, the font is created and stored, and failure is traced. Then the gfx left border width
 * is 0xD4, the owner is mgr, the open dialogs, the text pool and the text slots are cleared, the cached controls are null,
 * the set is owner, InitShadeTables runs, redraw is set and OpenDialog(this, dialog, cb) runs, and event input is on. */
bool CC_STDCALL RebuiltGuiEngine::Init(void *self, void *gfx, void *mgr, void *dialogSet, int32_t dialog, GuiDialogCallback cb,
                                       int32_t fontKind)
{
    if (gfx == nullptr || dialogSet == nullptr || mgr == nullptr)
        return false;

    DialogToIgnore = -1;
    EventInputFlag = 1;
    GuiHandle = gfx;
    if (GUI_GetGfxInterfaceVersion() != 0xE5) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: Wrong version of gfx engine!");
        return false;
    }

    bool scale = false;
    bool variant = false;
    int32_t heightOffset = 0;
    int32_t charset = ChooseFont(static_cast<uint32_t>(fontKind) - 5u, scale, heightOffset, variant);
    FontVariantFlag = variant ? 1 : 0;

    HDC hdc = engine::winapi::user32::GetDC(nullptr);
    if (hdc == nullptr) {
        GUI_BBSupportTracePrintF(0, "GUI ENGINE: No primary DC!");
        return false;
    }

    void **handles = FontHandles;
    for (int32_t i = 0; i < kFontCount; ++i) {
        const GuiFontTemplate &t = *reinterpret_cast<const GuiFontTemplate *>(kFontTemplates[i]);
        if (handles[i] != nullptr)
            engine::winapi::gdi32::DeleteObject(handles[i]);
        int32_t height = t.height + heightOffset;
        if (scale)
            height = engine::winapi::kernel32::MulDiv(height, engine::winapi::gdi32::GetDeviceCaps(hdc, 0x5A) * 4, 0x176);
        int32_t width = t.width;
        int32_t weight = t.weight;
        uint32_t quality = t.highQuality != 0 ? 4u : 0u;
        void *font = engine::winapi::gdi32::CreateFontA(height, width, 0, 0, weight, 0, 0, 0, static_cast<uint32_t>(charset), 0, 0, quality, 0,
                                     t.faceName);
        handles[i] = font;
        if (font == nullptr)
            GUI_BBSupportTracePrintF(0, "GUI ENGINE: Cannot create font!");
    }
    engine::winapi::user32::ReleaseDC(nullptr, hdc);

    GUI_SetWidthOfLeftGuiBorder(GuiHandle, 0xD4);

    GuiOwner = static_cast<resources::CGfxManager *>(mgr);
    for (uint32_t i = 0; i < kDialogCount; ++i)
        OpenedDialogs[i] = 0;
    __builtin_memset(TextPool, 0, sizeof TextPool);
    __builtin_memset(TextSlotUsed, 0, sizeof TextSlotUsed);
    for (int32_t i = 0; i < kCachedControlCount; ++i)
        CachedControls[i] = nullptr;
    GuiSetBase = static_cast<uint8_t *>(dialogSet);

    InitShadeTables(self);

    RedrawFlag = 1;
    OpenDialog(self, dialog, cb);
    EventInputFlag = 0;
    return true;
}

} /* namespace engine::guiengine */

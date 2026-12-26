/* RebuiltGuiEngine.hpp - the rebuilt exports, constructor and destructor of GuiEngine2.dll (its class IGuiEngine).
 * Exports are __stdcall with `this` as the first stack argument (QAG); ctor, dtor, InitShadeTables and CopyAssign are
 * __thiscall. They are static members that are installed over the original entry points (see GuiEngineHooks.cpp). */
#ifndef S4R_GUI_REBUILTGUIENGINE_HPP
#define S4R_GUI_REBUILTGUIENGINE_HPP

#include <stdint.h>
#include "engine/Rectangle.hpp"
#include "msvc6.h"
#include "engine/guiengine/GuiEngineGlobals.hpp"
#include "engine/guiengine/EditFlags.hpp"

namespace engine::guiengine {

class RebuiltGuiEngine {
public:
    static uint32_t CC_STDCALL GetGuiInterfaceVersion(void);
    static void *CC_THISCALL CopyAssign(void *self, const void *src);
    static const char *CC_STDCALL GetText(void *self, int32_t dialog, int32_t ctrl);
    static int32_t CC_STDCALL GetSliderPosition(void *self, int32_t dialog, int32_t ctrl);
    static bool CC_STDCALL GetDialogRect(void *self, int32_t dialog, Rectangle *rectangle);
    static bool CC_STDCALL SetFontTemplate(void *self, int32_t dialog, int32_t ctrl, int32_t font);
    static bool CC_STDCALL SetTooltipID(void *self, int32_t dialog, int32_t ctrl, int32_t text, int32_t text2);
    static bool CC_STDCALL SetImages(void *self, int32_t dialog, int32_t ctrl, int32_t image, int32_t image2);
    static bool CC_STDCALL SetUserLogoImage(void *self, int32_t dialog, int32_t ctrl, int32_t image);
    static bool CC_STDCALL SetEditProperties(void *self, int32_t dialog, int32_t ctrl, uint8_t maxLen, EditFlags flags);
    static void CC_STDCALL SetDlgToIgnore(void *self, int32_t dialog, bool ignore);
    static void CC_STDCALL EnableEventInput(void *self, bool enable);
    static void CC_STDCALL EnableShortcuts(void *self, bool enable);
    static bool CC_STDCALL SetText(void *self, int32_t dialog, int32_t ctrl, const char *text);
    static bool CC_STDCALL SetTooltip(void *self, const char *text);
    static bool CC_STDCALL SetTooltipExt(void *self, const char *text);
    static void CC_STDCALL EnableTooltipsExt(void *self, bool enable);
    static bool CC_STDCALL EnableControl(void *self, int32_t dialog, int32_t ctrl, bool enable);
    static bool CC_STDCALL SetControlVisibility(void *self, int32_t dialog, int32_t ctrl, bool visible);
    static bool CC_STDCALL SelectControl(void *self, int32_t dialog, int32_t ctrl, bool select);
    static bool CC_STDCALL ResetRadioGroup(void *self, int32_t dialog, int32_t ctrl);
    static bool CC_STDCALL SetSliderPosition(void *self, int32_t dialog, int32_t ctrl, int32_t value);
    static int32_t CC_STDCALL GetWrapPosition(void *self, int32_t dialog, int32_t ctrl);
    static void *CC_THISCALL ctor(void *self);
    static void CC_THISCALL dtor(void *self);
    static void CC_THISCALL InitShadeTables(void *self);
    static bool CC_STDCALL SetDialogRect(void *self, int32_t dialog, int32_t left, int32_t top, int32_t right, int32_t bottom);
    static bool CC_STDCALL MoveDialog(void *self, int32_t dialog, int32_t x, int32_t y);
    static bool CC_STDCALL UnlockOwnerImage(void *self, int32_t dialog, int32_t ctrl);
    static bool CC_STDCALL OpenDialog(void *self, int32_t dialog, GuiDialogCallback proc);
    static bool CC_STDCALL CloseDialog(void *self, int32_t dialog);
    static bool CC_STDCALL RenderGui(void *self);
    static void CC_STDCALL SetCtrlStatusCallback(void *self, GuiStatusCallback callback);
    static void CC_CDECL BuildRampTables(void);
    static bool CC_STDCALL LockOwnerImage(void *self, int32_t dialog, int32_t ctrl, int32_t *rect, uint16_t **pixels, uint32_t *pitch);
    static bool CC_STDCALL EraseOwnerImage(void *self, int32_t dialog, int32_t ctrl);
    static bool CC_STDCALL Init(void *self, void *gfx, void *mgr, void *dialogSet, int32_t dialog, GuiDialogCallback cb, int32_t fontKind);
    static void CC_STDCALL Resize(void *self, int32_t a, int32_t b, int32_t c, int32_t d);
    static void CC_CDECL ResizeSurfaces(void);
};

} /* namespace engine::guiengine */

#endif

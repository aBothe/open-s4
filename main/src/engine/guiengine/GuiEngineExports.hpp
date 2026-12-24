/* GuiEngineExports.hpp - rebuilt exports of GuiEngine2.dll (class IGuiEngine). The exports are __stdcall with `this` as the
 * first stack argument (QAG); operator= is __thiscall (QAE). The thunks are installed over the original entry points. */
#ifndef S4R_GUI_GUIENGINEEXPORTS_HPP
#define S4R_GUI_GUIENGINEEXPORTS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::guiengine {

uint32_t CC_STDCALL IGuiEngine_GetGuiInterfaceVersion(void);
void *CC_THISCALL IGuiEngine_CopyAssign(void *self, const void *src);
const char *CC_STDCALL IGuiEngine_GetText(void *self, int32_t dialog, int32_t ctrl);
int32_t CC_STDCALL IGuiEngine_GetSliderPosition(void *self, int32_t dialog, int32_t ctrl);
bool CC_STDCALL IGuiEngine_GetDialogRect(void *self, int32_t dialog, int32_t *rect);
bool CC_STDCALL IGuiEngine_SetFontTemplate(void *self, int32_t dialog, int32_t ctrl, int32_t font);
bool CC_STDCALL IGuiEngine_SetTooltipID(void *self, int32_t dialog, int32_t ctrl, int32_t text, int32_t text2);
bool CC_STDCALL IGuiEngine_SetImages(void *self, int32_t dialog, int32_t ctrl, int32_t image, int32_t image2);
bool CC_STDCALL IGuiEngine_SetUserLogoImage(void *self, int32_t dialog, int32_t ctrl, int32_t image);
bool CC_STDCALL IGuiEngine_SetEditProperties(void *self, int32_t dialog, int32_t ctrl, uint8_t a, uint8_t b);
void CC_STDCALL IGuiEngine_SetDlgToIgnore(void *self, int32_t dialog, bool ignore);
void CC_STDCALL IGuiEngine_EnableEventInput(void *self, bool enable);
void CC_STDCALL IGuiEngine_EnableShortcuts(void *self, bool enable);

bool CC_STDCALL IGuiEngine_SetText(void *self, int32_t dialog, int32_t ctrl, const char *text);
bool CC_STDCALL IGuiEngine_SetTooltip(void *self, const char *text);
bool CC_STDCALL IGuiEngine_SetTooltipExt(void *self, const char *text);
void CC_STDCALL IGuiEngine_EnableTooltipsExt(void *self, bool enable);
bool CC_STDCALL IGuiEngine_EnableControl(void *self, int32_t dialog, int32_t ctrl, bool enable);
bool CC_STDCALL IGuiEngine_SetControlVisibility(void *self, int32_t dialog, int32_t ctrl, bool visible);
bool CC_STDCALL IGuiEngine_SelectControl(void *self, int32_t dialog, int32_t ctrl, bool select);
bool CC_STDCALL IGuiEngine_ResetRadioGroup(void *self, int32_t dialog, int32_t ctrl);
bool CC_STDCALL IGuiEngine_SetSliderPosition(void *self, int32_t dialog, int32_t ctrl, int32_t value);

int32_t CC_STDCALL IGuiEngine_GetWrapPosition(void *self, int32_t dialog, int32_t ctrl);

} /* namespace engine::guiengine */

#endif

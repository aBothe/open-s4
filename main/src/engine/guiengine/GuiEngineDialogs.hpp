/* GuiEngineDialogs.hpp - ported dialog exports and constructor/destructor of GuiEngine2.dll (class IGuiEngine).
 * Convention: exports are __stdcall with `this` as the first stack argument (QAG), ctor/dtor/InitShadeTables are
 * __thiscall (QAE / AAE). The thunks are installed over the original entry points (see GuiEngineHooks.cpp). */
#ifndef S4R_GUI_GUIENGINEDIALOGS_HPP
#define S4R_GUI_GUIENGINEDIALOGS_HPP

#include <stdint.h>
#include "msvc6.h"
#include "engine/guiengine/GuiEngineGlobals.hpp"

namespace engine::guiengine {

void *CC_THISCALL IGuiEngine_ctor(void *self);
void CC_THISCALL IGuiEngine_dtor(void *self);
void CC_THISCALL IGuiEngine_InitShadeTables(void *self);
bool CC_STDCALL IGuiEngine_SetDialogRect(void *self, int32_t dialog, int32_t left, int32_t top, int32_t right, int32_t bottom);
bool CC_STDCALL IGuiEngine_MoveDialog(void *self, int32_t dialog, int32_t x, int32_t y);
bool CC_STDCALL IGuiEngine_UnlockOwnerImage(void *self, int32_t dialog, int32_t ctrl);
bool CC_STDCALL IGuiEngine_OpenDialog(void *self, int32_t dialog, GuiDialogCallback proc);
bool CC_STDCALL IGuiEngine_CloseDialog(void *self, int32_t dialog);
bool CC_STDCALL IGuiEngine_RenderGui(void *self);
void CC_STDCALL IGuiEngine_SetCtrlStatusCallback(void *self, GuiStatusCallback callback);

} /* namespace engine::guiengine */

#endif

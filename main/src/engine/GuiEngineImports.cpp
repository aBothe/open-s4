/* GuiEngineImports.cpp - GuiEngineImports: the import slots 0x5C123C .. 0x5C12C0 of the game. The exports of GuiEngine2.dll are
 * stdcall with `this` on the stack, its constructor and destructor thiscall, as the rebuilt functions are declared. */
#include "s4.h"
#include "engine/GuiEngineImports.hpp"
#include "engine/NoExeMode.hpp"
#include "engine/guiengine/GuiEventProc.hpp"
#include "engine/guiengine/RebuiltGuiEngine.hpp"

namespace engine {

namespace {

const uintptr_t kFirstSlot = 0x005C123Cu;
constexpr unsigned kSlotCount = 34;

} /* namespace */

void GuiEngineImports::InstallIfRequested()
{
    using guiengine::RebuiltGuiEngine;
    /* the slots are the exe's, read by its code only */
    if (NoExeMode::Active() || GetModuleHandleA("GuiEngine2.dll"))
        return;
    /* in the order of the exe's import table */
    const void *const imports[] = {
        reinterpret_cast<const void *>(&RebuiltGuiEngine::ctor),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::UnlockOwnerImage),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::LockOwnerImage),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::SetFontTemplate),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::SetControlVisibility),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::dtor),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::EraseOwnerImage),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::EnableTooltipsExt),
        reinterpret_cast<const void *>(&guiengine::GuiEventProc::Proc),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::GetDialogRect),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::GetSliderPosition),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::SetUserLogoImage),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::GetWrapPosition),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::MoveDialog),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::GetText),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::SetEditProperties),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::SetText),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::SetTooltipExt),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::SetTooltip),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::SetSliderPosition),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::SetTooltipID),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::ResetRadioGroup),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::SetImages),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::EnableControl),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::GetGuiInterfaceVersion),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::RenderGui),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::EnableEventInput),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::Init),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::OpenDialog),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::SetDlgToIgnore),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::CloseDialog),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::SelectControl),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::Resize),
        reinterpret_cast<const void *>(&RebuiltGuiEngine::SetCtrlStatusCallback),
    };
    static_assert(sizeof imports / sizeof imports[0] == kSlotCount, "one function per import slot");

    void **slots = reinterpret_cast<void **>(kFirstSlot);
    DWORD old = 0;
    if (!VirtualProtect(slots, kSlotCount * sizeof *slots, PAGE_READWRITE, &old)) {
        S4R_Log("GUI engine: cannot write the import slots");
        return;
    }
    for (unsigned i = 0; i < kSlotCount; i++)
        slots[i] = const_cast<void *>(imports[i]);
    VirtualProtect(slots, kSlotCount * sizeof *slots, old, &old);
    S4R_Log("GUI engine of S4Rebuild.dll in place of GuiEngine2.dll");
}

} /* namespace engine */

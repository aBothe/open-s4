/* EditorSettings.cpp - the functions of S4Editor.exe at 0x429920 to 0x429F80 that work on EditorSettings (GUI surface 1 and the
 * registry value names). Not ported: 0x429910 (a jump table of the code before it, not a function) and 0x429B90 (it creates a pen
 * with a LOGBRUSH pointer to stack memory that the function never fills; the value it passes is undefined, so a C++ version could
 * not reproduce it). */
#include <stdlib.h>
#include "settings/EditorSettings.hpp"

#include <stdint.h>
#include <windows.h>

#include "imports/GfxEngineImports.hpp"
#include "settings/EditorSettingsImports.hpp"

namespace editor {
namespace settings {

namespace {

using namespace imports;

constexpr int32_t kGuiSurfaceId = 1;
constexpr uintptr_t kLocalMachineRoot = 0x80000002u;
constexpr int32_t kLargestSelectableSlot = 5;
constexpr int32_t kSlotByteStride = 100;

/* the 14 stack arguments of the copy (vtable slot 0 or 1 of the owned object), in the order the original pushes them */
using CopyFunction = void(CC_THISCALL *)(void *object, uint32_t settingsAddressPlus4, uint32_t buffer, uint32_t copyC1,
                                         uint32_t copyC2, uint32_t copyD, uint32_t pitchHalf, uint32_t copyB1, uint32_t copyA1,
                                         uint32_t zero1, uint32_t zero2, uint32_t zero3, uint32_t zero4, uint32_t copyB2,
                                         uint32_t copyA2);

/* the copy of 0x429970 and 0x429A50, after their flag change: fill GUI surface 1 blue, copy through vtable slot, end the write */
void CopyThroughVtableSlot(EditorSettings *self, uint32_t vtableSlot) {
    void *engine = GfxEngine();
    if (engine == nullptr) {
        return;
    }
    ::editor::imports::gfxengine::SolidColorFillGuiSurface()(engine, kGuiSurfaceId, 0, 0, 0xFF);
    if (self->drawingBlocked != 0) {
        return;
    }
    engine = GfxEngine();
    uint32_t pitch = 0;
    uint16_t *buffer = ::editor::imports::gfxengine::BeginWriteToSurface()(engine, kGuiSurfaceId, &pitch);
    if (buffer == nullptr) {
        return;
    }
    void *object = self->ownedObject;
    void **vtable = *reinterpret_cast<void ***>(object);
    CopyFunction copy = reinterpret_cast<CopyFunction>(vtable[vtableSlot]);
    copy(object, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(self) + 4), static_cast<uint32_t>(reinterpret_cast<uintptr_t>(buffer)),
         self->copyParameterC, self->copyParameterC, self->copyParameterD, pitch >> 1, self->copyParameterB, self->copyParameterA,
         0, 0, 0, 0, self->copyParameterB, self->copyParameterA);
    ::editor::imports::gfxengine::EndWriteToSurface()(GfxEngine(), kGuiSurfaceId);
}

/* the checks that 0x429970 and 0x429A50 make before they change the flag (the flag itself is checked by each caller) */
bool CopyIsAllowed(const EditorSettings *self) {
    return self->surfaceUnavailable == 0 && !GfxInhibited() && self->ownedObject != nullptr && self->dcLocked == 0;
}

/* the value name exists in the key (RegQueryValueExA with no data buffers) */
bool RegistryValueExists(HKEY key, const char *valueName) {
    return RegQueryValueExA(key, valueName, nullptr, nullptr, nullptr, nullptr) == 0;
}

/* copies the string and its terminating zero, as the original's strlen and rep movs do */
void CopyStringWithTerminator(char *destination, const char *source) {
    for (;; ++source, ++destination) {
        *destination = *source;
        if (*source == '\0') {
            return;
        }
    }
}

} // namespace

/* 0x429920 (thiscall; ret) */
void EditorSettings::ReleaseOwnedObject() {
    if (ownedObject == nullptr) {
        return;
    }
    free(ownedObject);
    ownedObject = nullptr;
}

/* 0x429940 (thiscall; returns al) */
bool EditorSettings::HideGuiSurface() {
    uint32_t previousHidden = guiSurfaceHidden;
    guiSurfaceHidden = 1;
    bool wasVisible = previousHidden == 0;
    void *engine = GfxEngine();
    if (engine != nullptr) {
        ::editor::imports::gfxengine::SetVisibilityOfGuiSurface()(engine, kGuiSurfaceId, false);
    }
    return wasVisible;
}

/* 0x429B30 (thiscall; returns al) */
bool EditorSettings::ShowGuiSurface() {
    uint32_t previousHidden = guiSurfaceHidden;
    guiSurfaceHidden = 0;
    bool wasHidden = previousHidden == 1;
    void *engine = GfxEngine();
    if (engine != nullptr) {
        ::editor::imports::gfxengine::SetVisibilityOfGuiSurface()(engine, kGuiSurfaceId, true);
    }
    return wasHidden;
}

/* 0x429970 (thiscall; ret) */
void EditorSettings::BeginFilledCopy() {
    if (!CopyIsAllowed(this) || surfaceFilled != 0) {
        return;
    }
    surfaceFilled = 1;
    CopyThroughVtableSlot(this, 1);
}

/* 0x429A50 (thiscall; ret) */
void EditorSettings::EndFilledCopy() {
    if (!CopyIsAllowed(this) || surfaceFilled == 0) {
        return;
    }
    surfaceFilled = 0;
    CopyThroughVtableSlot(this, 0);
}

/* 0x429B60 (thiscall, one argument; ret 4) */
void EditorSettings::SetSelectedSlot(int32_t slot) {
    if (slot > kLargestSelectableSlot) {
        slot = 0;
    }
    if (slot == selectedSlot) {
        return;
    }
    selectedSlot = slot;
    selectedSlotOffset = slot * kSlotByteStride;
}

/* 0x429D40 (thiscall, three arguments; ret 0xC). The original's eax on return is not reproduced: no caller reads it. */
void EditorSettings::FitGuiSurfaceToOutput(int32_t width, int32_t height, bool skipRender) {
    if (surfaceUnavailable != 0) {
        return;
    }
    void *engine = GfxEngine();
    if (engine == nullptr) {
        return;
    }
    int32_t fittedWidth = width;
    if (fittedWidth > ::editor::imports::gfxengine::GetOutputWidth()(engine)) {
        fittedWidth = ::editor::imports::gfxengine::GetOutputWidth()(engine);
    }
    int32_t fittedHeight = height;
    if (fittedHeight > ::editor::imports::gfxengine::GetOutputHeight()(engine)) {
        fittedHeight = ::editor::imports::gfxengine::GetOutputHeight()(engine);
    }
    int32_t left = surfaceLeft;
    int32_t top = surfaceTop;
    surfaceRight = fittedWidth;
    surfaceBottom = fittedHeight;
    ::editor::imports::gfxengine::SetGuiSurfacePosition()(engine, kGuiSurfaceId, fittedWidth - left, fittedHeight - top);
    if (skipRender || RenderAndShowFrame() == 0) {
        return;
    }
    ::editor::imports::gfxengine::RenderFrame()(GfxEngine(), false, false);
    ::editor::imports::gfxengine::ShowFrame()(GfxEngine());
}

/* 0x429E00 (thiscall; returns this in eax). The names are the values' names of the registry, copied from the editor's strings. */
EditorSettings *EditorSettings::CopyDefaultRegistryNames() {
    CopyStringWithTerminator(userMapDirValueName, "UserMapDir");
    CopyStringWithTerminator(sourceMapDirValueName, "SourceMapDir");
    CopyStringWithTerminator(languageValueName, "Language");
    CopyStringWithTerminator(dataPathValueName, "DataPath");
    CopyStringWithTerminator(editorPathValueName, "EditorPath");
    CopyStringWithTerminator(helpValueName, "Help");
    CopyStringWithTerminator(browserValueName, "Browser");
    CopyStringWithTerminator(settingsRootKey, "SOFTWARE\\BlueByte\\Settlers4");
    CopyStringWithTerminator(editorRegistryKey, "SOFTWARE\\BlueByte\\Settlers4\\S4Editor");
    return this;
}

/* 0x429F80 (thiscall; returns eax 1 or 0). Opens the editor's key and checks five values, then the game's key for Language. */
bool EditorSettings::ProbeEditorRegistry() {
    HKEY key = nullptr;
    if (RegOpenKeyA(reinterpret_cast<HKEY>(kLocalMachineRoot), editorRegistryKey, &key) != 0) {
        return false;
    }
    bool editorValuesExist = RegistryValueExists(key, dataPathValueName) && RegistryValueExists(key, editorPathValueName) &&
                             RegistryValueExists(key, helpValueName) && RegistryValueExists(key, userMapDirValueName) &&
                             RegistryValueExists(key, sourceMapDirValueName);
    RegCloseKey(key);
    if (!editorValuesExist) {
        return false;
    }
    if (RegOpenKeyA(reinterpret_cast<HKEY>(kLocalMachineRoot), settingsRootKey, &key) != 0) {
        return false;
    }
    bool languageExists = RegistryValueExists(key, languageValueName);
    RegCloseKey(key);
    return languageExists;
}

/* hook thunks */
void CC_THISCALL S4R_EditorSettings_ReleaseOwnedObject(EditorSettings *self) { self->ReleaseOwnedObject(); }

bool CC_THISCALL S4R_EditorSettings_HideGuiSurface(EditorSettings *self) { return self->HideGuiSurface(); }

bool CC_THISCALL S4R_EditorSettings_ShowGuiSurface(EditorSettings *self) { return self->ShowGuiSurface(); }

void CC_THISCALL S4R_EditorSettings_BeginFilledCopy(EditorSettings *self) { self->BeginFilledCopy(); }

void CC_THISCALL S4R_EditorSettings_EndFilledCopy(EditorSettings *self) { self->EndFilledCopy(); }

void CC_THISCALL S4R_EditorSettings_SetSelectedSlot(EditorSettings *self, int32_t slot) { self->SetSelectedSlot(slot); }

void CC_THISCALL S4R_EditorSettings_FitGuiSurfaceToOutput(EditorSettings *self, int32_t width, int32_t height, bool skipRender) {
    self->FitGuiSurfaceToOutput(width, height, skipRender);
}

EditorSettings *CC_THISCALL S4R_EditorSettings_CopyDefaultRegistryNames(EditorSettings *self) {
    return self->CopyDefaultRegistryNames();
}

/* eax is set to 1 or 0 by the member; the thunk returns it whole, as the original leaves it */
int32_t CC_THISCALL S4R_EditorSettings_ProbeEditorRegistry(EditorSettings *self) { return self->ProbeEditorRegistry() ? 1 : 0; }

} // namespace settings
} // namespace editor

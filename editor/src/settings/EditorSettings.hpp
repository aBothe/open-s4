/* EditorSettings.hpp - the object S4Editor.exe passes as ecx to the functions 0x429920 to 0x429F80: the registry value names,
 * the GUI surface 1 state and the owned object that is drawn into the surface.
 * Name is a guess: no RTTI name or constructor of this object is in the 0x429000-0x42AFFF range. The name rests on the registry
 * functions (they read the object's value names) and on the GfxEngine calls (they act on GUI surface 1).
 * Layout is partly known; bytes not used here stay in unknown arrays. The object is far larger than the declared fields
 * (the last known field is at 0x80050); it is never created by the rebuild, only used through the pointer the original passes. */
#ifndef S4E_SETTINGS_EDITORSETTINGS_HPP
#define S4E_SETTINGS_EDITORSETTINGS_HPP

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace settings {

class EditorSettings {
  public:
    /* 0x429920 (thiscall, no argument; ret): frees the owned object through the editor's CRT free (0x44452E) and clears it */
    void ReleaseOwnedObject();

    /* 0x429940 (thiscall, no argument; returns al): marks GUI surface 1 hidden, hides it in the engine; true when it was visible */
    bool HideGuiSurface();

    /* 0x429B30 (thiscall, no argument; returns al): marks GUI surface 1 shown, shows it in the engine; true when it was hidden */
    bool ShowGuiSurface();

    /* 0x429970 (thiscall, no argument; ret): fills GUI surface 1 blue and copies the owned object into it (vtable slot 1) */
    void BeginFilledCopy();

    /* 0x429A50 (thiscall, no argument; ret): the counterpart of BeginFilledCopy, copies through vtable slot 0 */
    void EndFilledCopy();

    /* 0x429B60 (thiscall, one argument: the slot; ret 4): the slot is 0 when above 5; the byte offset is slot * 100 */
    void SetSelectedSlot(int32_t slot);

    /* 0x429D40 (thiscall, three arguments: width, height, skip render; ret 0xC): fits GUI surface 1 into the engine's output.
     * Returns nothing; the original leaves stale values in eax that no caller was seen to read. */
    void FitGuiSurfaceToOutput(int32_t width, int32_t height, bool skipRender);

    /* 0x429E00 (thiscall, no argument; returns the object in eax): copies the registry value names into the object */
    EditorSettings *CopyDefaultRegistryNames();

    /* 0x429F80 (thiscall, no argument; returns eax 1 or 0): true when the editor's registry values exist */
    bool ProbeEditorRegistry();

    /* the object's first field: a pointer owned by the object, freed by ReleaseOwnedObject; a polymorphic object (the
     * vtable slots 0 and 1 copy into GUI surface 1) */
    void *ownedObject;

    uint8_t unknown0x0004[0x204];

    /* the registry value names, each a 260-byte buffer (MAX_PATH); filled by CopyDefaultRegistryNames */
    char userMapDirValueName[260];         /* 0x208 */
    char sourceMapDirValueName[260];       /* 0x30C */
    char languageValueName[260];           /* 0x410 */
    char editorPathValueName[260];         /* 0x514 */
    char dataPathValueName[260];           /* 0x618 */
    char helpValueName[260];               /* 0x71C */
    char browserValueName[260];            /* 0x820 */
    char settingsRootKey[260];             /* 0x924: SOFTWARE\BlueByte\Settlers4 */
    char editorRegistryKey[260];           /* 0xA28: SOFTWARE\BlueByte\Settlers4\S4Editor */

    uint8_t unknown0x0B2C[0x80004 - 0x0B2C];

    int32_t surfaceLeft;                   /* 0x80004 */
    int32_t surfaceTop;                    /* 0x80008 */
    uint8_t drawingBlocked;                /* 0x8000C: non-zero stops the copy into the surface (guess) */
    uint8_t unknown0x0008000D;
    uint8_t dcLocked;                      /* 0x8000E: set before the surface's device context is taken (guess) */
    uint8_t unknown0x0008000F;
    int32_t surfaceRight;                  /* 0x80010: set to the fitted width */
    int32_t surfaceBottom;                 /* 0x80014: set to the fitted height */
    uint32_t guiSurfaceHidden;             /* 0x80018: 1 after HideGuiSurface, 0 after ShowGuiSurface */
    uint32_t copyParameterA;               /* 0x8001C: copy arguments, read by the copy (names are neutral: no evidence of meaning) */
    uint32_t copyParameterB;               /* 0x80020 */
    uint32_t copyParameterC;               /* 0x80024 */
    uint32_t copyParameterD;               /* 0x80028 */
    uint8_t unknown0x0008002C[0x80040 - 0x8002C];
    uint32_t surfaceFilled;                /* 0x80040: set by BeginFilledCopy, cleared by EndFilledCopy */
    int32_t selectedSlot;                  /* 0x80044 */
    int32_t selectedSlotOffset;            /* 0x80048: selectedSlot * 100 */
    uint8_t unknown0x0008004C[0x80050 - 0x8004C];
    uint32_t surfaceUnavailable;           /* 0x80050: set when the surface is too large for the copy (see the note in the report) */
};

static_assert(offsetof(EditorSettings, ownedObject) == 0x0000, "ownedObject");
static_assert(offsetof(EditorSettings, userMapDirValueName) == 0x0208, "userMapDirValueName");
static_assert(offsetof(EditorSettings, sourceMapDirValueName) == 0x030C, "sourceMapDirValueName");
static_assert(offsetof(EditorSettings, languageValueName) == 0x0410, "languageValueName");
static_assert(offsetof(EditorSettings, editorPathValueName) == 0x0514, "editorPathValueName");
static_assert(offsetof(EditorSettings, dataPathValueName) == 0x0618, "dataPathValueName");
static_assert(offsetof(EditorSettings, helpValueName) == 0x071C, "helpValueName");
static_assert(offsetof(EditorSettings, browserValueName) == 0x0820, "browserValueName");
static_assert(offsetof(EditorSettings, settingsRootKey) == 0x0924, "settingsRootKey");
static_assert(offsetof(EditorSettings, editorRegistryKey) == 0x0A28, "editorRegistryKey");
static_assert(offsetof(EditorSettings, surfaceLeft) == 0x80004, "surfaceLeft");
static_assert(offsetof(EditorSettings, surfaceTop) == 0x80008, "surfaceTop");
static_assert(offsetof(EditorSettings, drawingBlocked) == 0x8000C, "drawingBlocked");
static_assert(offsetof(EditorSettings, dcLocked) == 0x8000E, "dcLocked");
static_assert(offsetof(EditorSettings, surfaceRight) == 0x80010, "surfaceRight");
static_assert(offsetof(EditorSettings, surfaceBottom) == 0x80014, "surfaceBottom");
static_assert(offsetof(EditorSettings, guiSurfaceHidden) == 0x80018, "guiSurfaceHidden");
static_assert(offsetof(EditorSettings, copyParameterA) == 0x8001C, "copyParameterA");
static_assert(offsetof(EditorSettings, copyParameterB) == 0x80020, "copyParameterB");
static_assert(offsetof(EditorSettings, copyParameterC) == 0x80024, "copyParameterC");
static_assert(offsetof(EditorSettings, copyParameterD) == 0x80028, "copyParameterD");
static_assert(offsetof(EditorSettings, surfaceFilled) == 0x80040, "surfaceFilled");
static_assert(offsetof(EditorSettings, selectedSlot) == 0x80044, "selectedSlot");
static_assert(offsetof(EditorSettings, selectedSlotOffset) == 0x80048, "selectedSlotOffset");
static_assert(offsetof(EditorSettings, surfaceUnavailable) == 0x80050, "surfaceUnavailable");

/* hook thunks: the original's calling convention, the object in ecx, the replacement of each entry (hooks\settings.txt) */
void CC_THISCALL S4R_EditorSettings_ReleaseOwnedObject(EditorSettings *self);
bool CC_THISCALL S4R_EditorSettings_HideGuiSurface(EditorSettings *self);
bool CC_THISCALL S4R_EditorSettings_ShowGuiSurface(EditorSettings *self);
void CC_THISCALL S4R_EditorSettings_BeginFilledCopy(EditorSettings *self);
void CC_THISCALL S4R_EditorSettings_EndFilledCopy(EditorSettings *self);
void CC_THISCALL S4R_EditorSettings_SetSelectedSlot(EditorSettings *self, int32_t slot);
void CC_THISCALL S4R_EditorSettings_FitGuiSurfaceToOutput(EditorSettings *self, int32_t width, int32_t height, bool skipRender);
EditorSettings *CC_THISCALL S4R_EditorSettings_CopyDefaultRegistryNames(EditorSettings *self);
int32_t CC_THISCALL S4R_EditorSettings_ProbeEditorRegistry(EditorSettings *self);

} // namespace settings
} // namespace editor

#endif

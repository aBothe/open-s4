# GuiEngine2.dll data map

This is the map of the data inside the original DLL. The rebuild no longer reads any of it: the writable state is in `engine/guiengine/GuiEngineGlobals.hpp` and `TooltipWidget.hpp`, the constants are in `GuiEngineConstants.hpp`, and the scratch words and ramp tables of the blitters are in `engine/guiengine/blit/`. Only the DLL's own start-up code (the gaps that are not wiped) still uses its copies.

Generated from `GuiEngine2.dll` (image base 0x18800000) with pefile, the DLL data references of the disassembly (`guidata.txt`), and the names of the rebuilt code in `main\src\engine\guiengine\`. Sizes and initial values are read from the DLL image (`.bss` is zero). A name marked (guess) comes from its use only. `Users` lists the functions whose code references the object (`sub_` = not yet named). Read-only values are in `main\src\engine\guiengine\GuiEngineConstants.hpp`.

## Sections

- `.rdata` 0x18809000-0x1880AF1D: import table, read-only constants, font records
- `.data` 0x1880B000-0x18811E8F: the first 0x1000 bytes hold file data (CRT list, messages, tables); the rest is zero at load (`.bss`)

## Lines that are not objects

| Address | Size | Kind | Note |
|---|---|---|---|
| 0x18809000-0x188090E3 | 0xE8 | IAT (import address table) | 51 import slots (BB_Support 1, KERNEL32 3, USER32 3, GDI32 9, GfxEngine 17, MSVCRT 14, MSVCP60 4); `jmp [slot]` thunks at 0x18809088-0x18809094 call through them. GDI32, GfxEngine, USER32, MSVCRT, MSVCP60, KERNEL32, BB_Support; slots are called as `call [slot]` or `jmp [slot]`. Not rebuilt: the imports go away with the DLL. |
| 0x1880B000-0x1880B02B | 0x2C | CRT initializer list (function pointers) | 11 dwords: `0x1880B000` = 0 (skipped), `0x1880B004`..`0x1880B028` = 0x18803970, 0x188039B0, 0x188071A0, 0x188071E0, 0x18807A00, 0x18807A40, 0x18808520, 0x18808560, 0x18807A80, 0x18807AC0 (9 static initializers; the last two build PlainTooltip and ExtTooltip). `0x1880B02C` = end pointer, pushed by `0x1880871C` (_initterm). |

## Objects

| Address | Size | C type | Name | Initial value | Users | Note |
|---|---|---|---|---|---|---|
| 0x188091D4 | 0x10 | float[4] | kFloatsRound (guess) | (constant; see GuiEngineConstants.hpp) | SetSliderPosition (0x188031E0), sub_188040E0, sub_18804820, GuiEngine2_EventProc (0x18804B60), sub_18806AF0, sub_18806BE0, sub_18806DA0 | 0.5f, 0.01f, 0.0f, 0.6f; fadd/fmul operands |
| 0x188091D8 | - | (inside object) | kFloatsRound (guess)+0x4 | (inside object) | SetSliderPosition (0x188031E0), sub_188040E0, sub_18806AF0, sub_18806BE0, sub_18806DA0 | inside a listed object |
| 0x188091E0 | - | (inside object) | kFloatsRound (guess)+0xC | (inside object) | sub_18804820 | inside a listed object |
| 0x188091E4 | 0x10 | int32_t[4] | kIntsDialogPush (guess) | (constant; see GuiEngineConstants.hpp) | sub_18806600 | 42, 1, 1, 1; the address is pushed by 0x18806600 |
| 0x188092B0 | 0x40 | int32_t[16] | kLookup92B0 (guess) | (constant; see GuiEngineConstants.hpp) | sub_18804820 | index table of 18804820; high halves 0 or 2 |
| 0x188092F0 | 0x63C | uint8_t[19][0x54] | kFontTemplatesA (guess) | 19 records, bytes in GuiEngineConstants.hpp | sub_18804820 | second set of 19 font records (same layout as FontTemplate) |
| 0x188092FC | - | (inside object) | kFontTemplatesA (guess)+0xC | (inside object) | sub_18804820 | inside a listed object |
| 0x18809300 | - | (inside object) | kFontTemplatesA (guess)+0x10 | (inside object) | sub_18804820 | inside a listed object |
| 0x18809304 | - | (inside object) | kFontTemplatesA (guess)+0x14 | (inside object) | sub_18804820 | inside a listed object |
| 0x18809308 | - | (inside object) | kFontTemplatesA (guess)+0x18 | (inside object) | sub_18804820 | inside a listed object |
| 0x1880930C | - | (inside object) | kFontTemplatesA (guess)+0x1C | (inside object) | sub_18804820 | inside a listed object |
| 0x18809311 | - | (inside object) | kFontTemplatesA (guess)+0x21 | (inside object) | sub_18804820 | inside a listed object |
| 0x1880992C | 0x14 | float[5] | kFloatsScale (guess) | (constant; see GuiEngineConstants.hpp) | sub_188040E0, GuiEngine2_EventProc (0x18804B60), InitShadeTables (0x188072D0) | 16.0f, 100.0f, 0.0f, 0.08f, 0.08f |
| 0x18809930 | - | (inside object) | kFloatsScale (guess)+0x4 | (inside object) | GuiEngine2_EventProc (0x18804B60) | inside a listed object |
| 0x18809938 | - | (inside object) | kFloatsScale (guess)+0xC | (inside object) | InitShadeTables (0x188072D0) | inside a listed object |
| 0x1880993C | - | (inside object) | kFloatsScale (guess)+0x10 | (inside object) | InitShadeTables (0x188072D0) | inside a listed object |
| 0x18809940 | 0x63C | uint8_t[19][0x54] | FontTemplate (kFontTemplates) | 19 records, bytes in GuiEngineConstants.hpp | Init (0x188075D0) | 19 font records, kFontTemplates in GuiEngineConstants.hpp |
| 0x18809962 | - | (inside object) | FontTemplate (kFontTemplates)+0x22 | (inside object) | Init (0x188075D0) | inside a listed object |
| 0x18809F7C | 0x18 | float[6] | kFloatsTable9F7C (guess) | (constant; see GuiEngineConstants.hpp) | InitShadeTables (0x188072D0) | 3.0f, 10.0f, 12.0f, 4.0f, 150.0f, 1.0f; fmul/fadd operands of 188072d0 |
| 0x18809F80 | - | (inside object) | kFloatsTable9F7C (guess)+0x4 | (inside object) | InitShadeTables (0x188072D0) | inside a listed object |
| 0x18809F84 | - | (inside object) | kFloatsTable9F7C (guess)+0x8 | (inside object) | InitShadeTables (0x188072D0) | inside a listed object |
| 0x18809F88 | - | (inside object) | kFloatsTable9F7C (guess)+0xC | (inside object) | InitShadeTables (0x188072D0) | inside a listed object |
| 0x18809F8C | - | (inside object) | kFloatsTable9F7C (guess)+0x10 | (inside object) | InitShadeTables (0x188072D0) | inside a listed object |
| 0x18809F90 | - | (inside object) | kFloatsTable9F7C (guess)+0x14 | (inside object) | InitShadeTables (0x188072D0) | inside a listed object |
| 0x18809F9E | ? | - | loop bound / address only (guess) | - | Init (0x188075D0) | address only, no data (see report) |
| 0x1880B040 | 0x4 | int32_t | LockedKey | 0xFFFFFFFF (-1) | LockOwnerImage (0x18802E20), UnlockOwnerImage (0x18802FD0), EraseOwnerImage (0x18803070) | id of the locked owner image, -1 = none (GuiEngineGlobals.hpp) |
| 0x1880B044 | 0x41 | char[] | kMsgBackgroundGfxOwnerDrawNotAccessible | text: 'GUI ENGINE: Background gfx in owner draw control not accessible!' | LockOwnerImage (0x18802E20), EraseOwnerImage (0x18803070) | message text (read-only, .data) |
| 0x1880B088 | 0x4A | char[] | kMsgNoPrevSliderAreaControl | text: 'GUI ENGINE: No previous control GUI_CNTRL_SLIDERAREA of GUI_CNTRL_SLIDER!' | SetSliderPosition (0x188031E0), sub_18806AF0, sub_18806BE0 | message text (read-only, .data) |
| 0x1880B0D4 | 0x4 | int32_t | EditCaretState (guess) | 0x3 (3) | GuiEngine2_EventProc (0x18804B60), sub_18806F30 | set to 3 by 18804c8d and friends |
| 0x1880B0D8 | 0x4 | int32_t | g_1880B0D8 (guess) | 0xFFFFFFFF (-1) | GuiEngine2_EventProc (0x18804B60) | read/written in 18804b60 and 18805d5f |
| 0x1880B0DC | 0x4 | int32_t | g_1880B0DC (guess) | 0xFFFFFFFF (-1) | GuiEngine2_EventProc (0x18804B60) | compared in 18804b60 (dialog/owner id?) |
| 0x1880B0E0 | 0x39 | char[] | kMsgCannotOpenDialogNoStringCache | text: 'GUI ENGINE: Cannot open dialog. Not enough string cache!' | OpenDialog (0x188039F0) | message text (read-only, .data) |
| 0x1880B11C | 0x37 | char[] | kMsgBackgroundGfxGreaterThanDialog | text: 'GUI ENGINE: Background gfx is greater than the dialog!' | sub_18803C70 | message text (read-only, .data) |
| 0x1880B154 | 0x2C | char[] | kMsgDialogPackedIllegal | text: 'GUI ENGINE: Dialog is packed. Illegal data!' | sub_18803C70 | message text (read-only, .data) |
| 0x1880B180 | 0x34 | char[] | kMsgNoSourceDataGfxManager | text: "GUI ENGINE: Can't get source data from gfx manager." | sub_18803C70 | message text (read-only, .data) |
| 0x1880B1B4 | 0x1F | char[] | kMsgNoTextDC | text: "GUI ENGINE: Can't get text DC." | sub_18803C70 | message text (read-only, .data) |
| 0x1880B1D4 | 0x2B | char[] | kMsgBackgroundGfxNotAccessible | text: 'GUI ENGINE: Background gfx not accessible!' | sub_188040E0 | message text (read-only, .data) |
| 0x1880B200 | 0x2F | char[] | kMsgControlExceedsContainer | text: 'GUI ENGINE: Control exceeds container surface!' | sub_188040E0 | message text (read-only, .data) |
| 0x1880B230 | 0x3F | char[] | kMsgControlSizeMismatchFormat | text: 'GUI ENGINE: Control size mismatch or illegal gfx data! ID: %d ' | sub_188040E0 | message text (read-only, .data) |
| 0x1880B270 | 0x32 | char[] | kMsgNoPaletteForControl | text: 'GUI ENGINE: No palette for gui control available!' | sub_188040E0 | message text (read-only, .data) |
| 0x1880B2A4 | 0x2E | char[] | kMsgNoGfxForControl | text: 'GUI ENGINE: No gfx for gui control available!' | sub_188040E0 | message text (read-only, .data) |
| 0x1880B2D4 | 0x2B | char[] | kMsgWrongGfxIndexUserLogo | text: 'GUI ENGINE: Wrong gfx index for user logo!' | sub_188040E0 | message text (read-only, .data) |
| 0x1880B300 | 0x32 | char[] | kMsgSliderAreaNotFound | text: "GUI ENGINE: Illegal data. Can't find slider area." | GuiEngine2_EventProc (0x18804B60) | message text (read-only, .data) |
| 0x1880B334 | 0x21 | char[] | kMsgRefreshingSurfaces | text: 'GUI ENGINE: Refreshing surfaces!' | GuiEngine2_EventProc (0x18804B60) | message text (read-only, .data) |
| 0x1880B358 | 0x42 | char[] | kMsgNoSourceDataMaskTest | text: "GUI ENGINE: Can't get source data from gfx manager for mask test." | sub_18806260 | message text (read-only, .data) |
| 0x1880B39C | 0x1D | char[] | kMsgNoDC | text: 'GUI ENGINE: No DC available!' | sub_18806600, sub_18807F80 | message text (read-only, .data) |
| 0x1880B3BC | 0x4 | int32_t | DialogToIgnore | 0xFFFFFFFF (-1) | SetDlgToIgnore (0x18803920), OpenDialog (0x188039F0), Init (0x188075D0) | dialog index to ignore, -1 = none |
| 0x1880B3C0 | 0x20 | char[] | kMsgCannotCreateFont | text: 'GUI ENGINE: Cannot create font!' | Init (0x188075D0) | message text (read-only, .data) |
| 0x1880B3E0 | 0x1B | char[] | kMsgNoPrimaryDC | text: 'GUI ENGINE: No primary DC!' | Init (0x188075D0) | message text (read-only, .data) |
| 0x1880B3FC | 0x29 | char[] | kMsgWrongGfxEngineVersion | text: 'GUI ENGINE: Wrong version of gfx engine!' | Init (0x188075D0) | message text (read-only, .data) |
| 0x1880B428 | 0x2D | char[] | kMsgTooltipSetVisibleError | text: 'GUI ENGINE: Error while set tooltip visible!' | sub_18807BD0, sub_18808020, sub_18808350 | message text (read-only, .data) |
| 0x1880B458 | 0x35 | char[] | kMsgTooltipRenderTextError | text: 'GUI ENGINE: Cannot render text into tooltip surface!' | sub_18807BD0, sub_18808020, sub_18808350 | message text (read-only, .data) |
| 0x1880B490 | 0x29 | char[] | kMsgTooltipLockError | text: 'GUI ENGINE: Cannot lock tooltip surface!' | sub_18807BD0, sub_18808020, sub_18808350 | message text (read-only, .data) |
| 0x1880B4BC | 0x28 | char[] | kMsgTooltipSetSurfaceError | text: 'GUI ENGINE: Cannot set tooltip surface!' | sub_18807BD0 | message text (read-only, .data) |
| 0x1880B4E4 | 0x2A | char[] | kMsgTooltipClearSurfaceError | text: 'GUI ENGINE: Cannot clear tooltip surface!' | sub_18807BD0, sub_18808020, sub_18808350 | message text (read-only, .data) |
| 0x1880B510 | 0x2B | char[] | kMsgTooltipCreateSurfaceError | text: 'GUI ENGINE: Cannot create tooltip surface!' | sub_18807BD0, sub_18808020 | message text (read-only, .data) |
| 0x1880B53C | 0x2B | char[] | kMsgTooltipDeleteSurfaceError | text: 'GUI ENGINE: Cannot delete tooltip surface!' | TooltipWidget::ReleaseSurface (0x18807F20) | message text (read-only, .data) |
| 0x1880B570 | 0x4 | int32_t (guess) | g_1880B570 (guess) | 0 (zero) | sub_18802150 | unnamed, from use only |
| 0x1880B574 | 0x4 | int32_t (guess) | g_1880B574 (guess) | 0 (zero) | sub_18801BD0 | unnamed, from use only |
| 0x1880B578 | 0x4 | int32_t (guess) | g_1880B578 (guess) | 0 (zero) | sub_18801BD0 | unnamed, from use only |
| 0x1880B57C | 0x4 | int32_t (guess) | g_1880B57C (guess) | 0 (zero) | sub_18801260 | unnamed, from use only |
| 0x1880B580 | 0x4 | int32_t (guess) | g_1880B580 (guess) | 0 (zero) | sub_18801F70 | unnamed, from use only |
| 0x1880B584 | 0x4 | int32_t (guess) | g_1880B584 (guess) | 0 (zero) | sub_18802150 | unnamed, from use only |
| 0x1880B588 | 0x4 | int32_t (guess) | g_1880B588 (guess) | 0 (zero) | sub_188020C0 | unnamed, from use only |
| 0x1880B58C | 0x4 | int32_t (guess) | g_1880B58C (guess) | 0 (zero) | sub_18801810 | unnamed, from use only |
| 0x1880B590 | 0x4 | int32_t (guess) | g_1880B590 (guess) | 0 (zero) | sub_188010B0 | unnamed, from use only |
| 0x1880B594 | 0x4 | int32_t (guess) | g_1880B594 (guess) | 0 (zero) | sub_18801DA0 | unnamed, from use only |
| 0x1880B598 | 0x4 | int32_t (guess) | g_1880B598 (guess) | 0 (zero) | sub_188023D0 | unnamed, from use only |
| 0x1880B59C | 0x4 | int32_t (guess) | g_1880B59C (guess) | 0 (zero) | sub_18802510 | unnamed, from use only |
| 0x1880B5A0 | 0x4 | int32_t (guess) | g_1880B5A0 (guess) | 0 (zero) | sub_18801260 | unnamed, from use only |
| 0x1880B5A4 | 0x4 | int32_t (guess) | g_1880B5A4 (guess) | 0 (zero) | sub_18801BD0 | unnamed, from use only |
| 0x1880B5A8 | 0x4 | int32_t (guess) | g_1880B5A8 (guess) | 0 (zero) | sub_18801BD0 | unnamed, from use only |
| 0x1880B5AC | 0x4 | int32_t (guess) | g_1880B5AC (guess) | 0 (zero) | sub_188019F0 | unnamed, from use only |
| 0x1880B5B0 | 0x4 | int32_t (guess) | g_1880B5B0 (guess) | 0 (zero) | sub_18801F70 | unnamed, from use only |
| 0x1880B5B4 | 0x4 | int32_t (guess) | g_1880B5B4 (guess) | 0 (zero) | sub_188010B0 | unnamed, from use only |
| 0x1880B5B8 | 0x4 | int32_t (guess) | g_1880B5B8 (guess) | 0 (zero) | sub_18802030 | unnamed, from use only |
| 0x1880B5BC | 0x4 | int32_t (guess) | g_1880B5BC (guess) | 0 (zero) | sub_188010B0 | unnamed, from use only |
| 0x1880B5C0 | 0x4 | int32_t (guess) | g_1880B5C0 (guess) | 0 (zero) | sub_18802150 | unnamed, from use only |
| 0x1880B5C4 | 0x4 | int32_t (guess) | g_1880B5C4 (guess) | 0 (zero) | sub_188023D0 | unnamed, from use only |
| 0x1880B5C8 | 0x4 | int32_t (guess) | g_1880B5C8 (guess) | 0 (zero) | sub_188019F0 | unnamed, from use only |
| 0x1880B5CC | 0x4 | int32_t (guess) | g_1880B5CC (guess) | 0 (zero) | sub_18802150 | unnamed, from use only |
| 0x1880B5D0 | 0x4 | int32_t (guess) | g_1880B5D0 (guess) | 0 (zero) | sub_18802030 | unnamed, from use only |
| 0x1880B5D4 | 0x4 | int32_t (guess) | g_1880B5D4 (guess) | 0 (zero) | sub_188010B0 | unnamed, from use only |
| 0x1880B5D8 | 0x4 | int32_t (guess) | g_1880B5D8 (guess) | 0 (zero) | sub_18801670 | unnamed, from use only |
| 0x1880B5DC | 0x4 | int32_t (guess) | g_1880B5DC (guess) | 0 (zero) | sub_18801670 | unnamed, from use only |
| 0x1880B5E0 | 0x4 | int32_t (guess) | g_1880B5E0 (guess) | 0 (zero) | sub_18801260 | unnamed, from use only |
| 0x1880B5E4 | 0x4 | int32_t (guess) | g_1880B5E4 (guess) | 0 (zero) | sub_188023D0 | unnamed, from use only |
| 0x1880B5E8 | 0x4 | int32_t (guess) | g_1880B5E8 (guess) | 0 (zero) | sub_18802030 | unnamed, from use only |
| 0x1880B5EC | 0x2 | uint16_t (guess) | g_1880B5EC (guess) | 0 (zero) | sub_188020C0 | unnamed, from use only |
| 0x1880B5F0 | 0x4 | int32_t (guess) | g_1880B5F0 (guess) | 0 (zero) | sub_188019F0 | unnamed, from use only |
| 0x1880B5F4 | 0x4 | int32_t (guess) | g_1880B5F4 (guess) | 0 (zero) | sub_18801260 | unnamed, from use only |
| 0x1880B5F8 | 0x4 | int32_t (guess) | g_1880B5F8 (guess) | 0 (zero) | sub_188019F0 | unnamed, from use only |
| 0x1880B5FC | 0x4 | int32_t (guess) | g_1880B5FC (guess) | 0 (zero) | sub_18801DA0 | unnamed, from use only |
| 0x1880B600 | 0x4 | int32_t (guess) | g_1880B600 (guess) | 0 (zero) | sub_188019F0 | unnamed, from use only |
| 0x1880B604 | 0x4 | int32_t (guess) | g_1880B604 (guess) | 0 (zero) | sub_18801260 | unnamed, from use only |
| 0x1880B608 | 0x4 | int32_t (guess) | g_1880B608 (guess) | 0 (zero) | sub_18801DA0 | unnamed, from use only |
| 0x1880B60C | 0x4 | int32_t (guess) | g_1880B60C (guess) | 0 (zero) | sub_18802150 | unnamed, from use only |
| 0x1880B610 | 0x4 | int32_t (guess) | g_1880B610 (guess) | 0 (zero) | sub_18801810 | unnamed, from use only |
| 0x1880B614 | 0x4 | int32_t (guess) | g_1880B614 (guess) | 0 (zero) | sub_18802150 | unnamed, from use only |
| 0x1880B618 | 0x4 | int32_t (guess) | g_1880B618 (guess) | 0 (zero) | sub_18801810 | unnamed, from use only |
| 0x1880B61C | 0x4 | int32_t (guess) | g_1880B61C (guess) | 0 (zero) | sub_18801DA0 | unnamed, from use only |
| 0x1880B620 | 0x4 | int32_t (guess) | g_1880B620 (guess) | 0 (zero) | sub_18802030 | unnamed, from use only |
| 0x1880B624 | 0x4 | int32_t (guess) | g_1880B624 (guess) | 0 (zero) | sub_188020C0 | unnamed, from use only |
| 0x1880B628 | 0x4 | int32_t (guess) | g_1880B628 (guess) | 0 (zero) | sub_18801F70 | unnamed, from use only |
| 0x1880B62C | 0x4 | int32_t (guess) | g_1880B62C (guess) | 0 (zero) | sub_188010B0 | unnamed, from use only |
| 0x1880B630 | 0x4 | int32_t (guess) | g_1880B630 (guess) | 0 (zero) | sub_188010B0 | unnamed, from use only |
| 0x1880B634 | 0x4 | int32_t (guess) | g_1880B634 (guess) | 0 (zero) | sub_188010B0 | unnamed, from use only |
| 0x1880B638 | 0x4 | int32_t (guess) | g_1880B638 (guess) | 0 (zero) | sub_188023D0 | unnamed, from use only |
| 0x1880B63C | 0x4 | int32_t (guess) | g_1880B63C (guess) | 0 (zero) | sub_18802510 | unnamed, from use only |
| 0x1880B640 | 0x4 | int32_t (guess) | g_1880B640 (guess) | 0 (zero) | sub_188023D0 | unnamed, from use only |
| 0x1880B644 | 0x4 | int32_t (guess) | g_1880B644 (guess) | 0 (zero) | sub_18802510 | unnamed, from use only |
| 0x1880B648 | 0x60 | uint8_t[96] | RampTable96 | zero | sub_18801000, sub_18801BD0, sub_18801DA0 | i / 3 (BuildRampTables) |
| 0x1880B6A8 | 0x4 | int32_t (guess) | g_1880B6A8 (guess) | 0 (zero) | sub_18801670 | unnamed, from use only |
| 0x1880B6AC | 0x4 | int32_t (guess) | g_1880B6AC (guess) | 0 (zero) | sub_18802510 | unnamed, from use only |
| 0x1880B6B0 | 0x4 | int32_t (guess) | g_1880B6B0 (guess) | 0 (zero) | sub_188010B0 | unnamed, from use only |
| 0x1880B6B4 | 0x4 | int32_t (guess) | g_1880B6B4 (guess) | 0 (zero) | sub_18801F70 | unnamed, from use only |
| 0x1880B6B8 | 0x4 | int32_t (guess) | g_1880B6B8 (guess) | 0 (zero) | sub_18801DA0 | unnamed, from use only |
| 0x1880B6BC | 0x4 | int32_t (guess) | g_1880B6BC (guess) | 0 (zero) | sub_188010B0 | unnamed, from use only |
| 0x1880B6C0 | 0x4 | int32_t (guess) | g_1880B6C0 (guess) | 0 (zero) | sub_18802510 | unnamed, from use only |
| 0x1880B6C4 | 0x4 | int32_t (guess) | g_1880B6C4 (guess) | 0 (zero) | sub_18802150 | unnamed, from use only |
| 0x1880B6C8 | 0x2 | uint16_t (guess) | g_1880B6C8 (guess) | 0 (zero) | sub_18802030 | unnamed, from use only |
| 0x1880B6CC | 0x4 | int32_t (guess) | g_1880B6CC (guess) | 0 (zero) | sub_18802510 | unnamed, from use only |
| 0x1880B6D0 | 0x4 | int32_t (guess) | g_1880B6D0 (guess) | 0 (zero) | sub_18801670 | unnamed, from use only |
| 0x1880B6D4 | 0x4 | int32_t (guess) | g_1880B6D4 (guess) | 0 (zero) | sub_18802510 | unnamed, from use only |
| 0x1880B6D8 | 0x4 | int32_t (guess) | g_1880B6D8 (guess) | 0 (zero) | sub_18801810 | unnamed, from use only |
| 0x1880B6DC | 0x4 | int32_t (guess) | g_1880B6DC (guess) | 0 (zero) | sub_188020C0 | unnamed, from use only |
| 0x1880B6E0 | 0x4 | int32_t (guess) | g_1880B6E0 (guess) | 0 (zero) | sub_18802150 | unnamed, from use only |
| 0x1880B6E4 | 0x4 | int32_t (guess) | g_1880B6E4 (guess) | 0 (zero) | sub_18801BD0 | unnamed, from use only |
| 0x1880B6E8 | 0x4 | int32_t (guess) | g_1880B6E8 (guess) | 0 (zero) | sub_18802510 | unnamed, from use only |
| 0x1880B6EC | 0x2 | uint16_t (guess) | g_1880B6EC (guess) | 0 (zero) | sub_18801F70 | unnamed, from use only |
| 0x1880B6F0 | 0x4 | int32_t (guess) | g_1880B6F0 (guess) | 0 (zero) | sub_188019F0 | unnamed, from use only |
| 0x1880B6F4 | 0x4 | int32_t (guess) | g_1880B6F4 (guess) | 0 (zero) | sub_188023D0 | unnamed, from use only |
| 0x1880B6F8 | 0x4 | int32_t (guess) | g_1880B6F8 (guess) | 0 (zero) | sub_18801F70 | unnamed, from use only |
| 0x1880B6FC | 0x4 | int32_t (guess) | g_1880B6FC (guess) | 0 (zero) | sub_18802510 | unnamed, from use only |
| 0x1880B700 | 0x4 | int32_t (guess) | g_1880B700 (guess) | 0 (zero) | sub_18801810 | unnamed, from use only |
| 0x1880B704 | 0x4 | int32_t (guess) | g_1880B704 (guess) | 0 (zero) | sub_18801670 | unnamed, from use only |
| 0x1880B708 | 0x4 | int32_t (guess) | g_1880B708 (guess) | 0 (zero) | sub_188023D0 | unnamed, from use only |
| 0x1880B70C | 0x4 | int32_t (guess) | g_1880B70C (guess) | 0 (zero) | sub_18802030 | unnamed, from use only |
| 0x1880B710 | 0x4 | int32_t (guess) | g_1880B710 (guess) | 0 (zero) | sub_18802510 | unnamed, from use only |
| 0x1880B714 | 0x4 | int32_t (guess) | g_1880B714 (guess) | 0 (zero) | sub_18801260 | unnamed, from use only |
| 0x1880B718 | 0x4 | int32_t (guess) | g_1880B718 (guess) | 0 (zero) | sub_18801F70 | unnamed, from use only |
| 0x1880B71C | 0x4 | int32_t (guess) | g_1880B71C (guess) | 0 (zero) | sub_188023D0 | unnamed, from use only |
| 0x1880B720 | 0x4 | int32_t (guess) | g_1880B720 (guess) | 0 (zero) | sub_18802510 | unnamed, from use only |
| 0x1880B724 | 0x4 | int32_t (guess) | g_1880B724 (guess) | 0 (zero) | sub_188010B0 | unnamed, from use only |
| 0x1880B728 | 0x4 | int32_t (guess) | g_1880B728 (guess) | 0 (zero) | sub_188010B0 | unnamed, from use only |
| 0x1880B72C | 0x4 | int32_t (guess) | g_1880B72C (guess) | 0 (zero) | sub_18802150 | unnamed, from use only |
| 0x1880B730 | 0x4 | int32_t (guess) | g_1880B730 (guess) | 0 (zero) | sub_18801DA0 | unnamed, from use only |
| 0x1880B734 | 0x4 | int32_t (guess) | g_1880B734 (guess) | 0 (zero) | sub_18802150 | unnamed, from use only |
| 0x1880B738 | 0x4 | int32_t (guess) | g_1880B738 (guess) | 0 (zero) | sub_18802150 | unnamed, from use only |
| 0x1880B73C | 0x4 | int32_t (guess) | g_1880B73C (guess) | 0 (zero) | sub_188020C0 | unnamed, from use only |
| 0x1880B740 | 0x40 | uint8_t[64] | RampTable64 | zero | sub_18801000, sub_188019F0 | min(i + 2i/5, 63) |
| 0x1880B780 | 0x20 | uint8_t[32] | RampTable32 | zero | sub_18801000, sub_18801810, sub_188019F0 | min(i + 2i/5, 31) |
| 0x1880B7A0 | 0x4 | int32_t (guess) | g_1880B7A0 (guess) | 0 (zero) | sub_188010B0 | unnamed, from use only |
| 0x1880B7A4 | 0x4 | int32_t (guess) | g_1880B7A4 (guess) | 0 (zero) | sub_188020C0 | unnamed, from use only |
| 0x1880B7A8 | 0x4 | int32_t (guess) | g_1880B7A8 (guess) | 0 (zero) | sub_18802150 | unnamed, from use only |
| 0x1880B7AC | 0x4 | int32_t (guess) | g_1880B7AC (guess) | 0 (zero) | sub_18802150 | unnamed, from use only |
| 0x1880B7B0 | 0x4 | int32_t (guess) | g_1880B7B0 (guess) | 0 (zero) | sub_18801BD0 | unnamed, from use only |
| 0x1880B7B4 | 0x4 | int32_t (guess) | g_1880B7B4 (guess) | 0 (zero) | sub_18801670 | unnamed, from use only |
| 0x1880B7B8 | 0x4 | int32_t (guess) | g_1880B7B8 (guess) | 0 (zero) | sub_18801810 | unnamed, from use only |
| 0x1880B7BC | ? | unknown (guess) | g_1880B7BC (guess) | - | sub_18803970 | unnamed, from use only |
| 0x1880B7BD | ? | unknown (guess) | g_1880B7BD (guess) | - | sub_18803970 | unnamed, from use only |
| 0x1880B7C0 | 0x4 | int32_t (guess) | g_1880B7C0 (guess) | 0 (zero) | GuiEngine2_EventProc (0x18804B60) | unnamed, from use only |
| 0x1880B7C4 | 0x5DC0 | char[80][300] | TextPool | zero | SetText (0x188026C0), GetText (0x188028E0), GetWrapPosition (0x18803710), OpenDialog (0x188039F0), sub_18804820, GuiEngine2_EventProc (0x18804B60), sub_18806600, sub_18806910, sub_18806F30, Init (0x188075D0), CloseDialog (0x18807860) | 80 text slots of 300 bytes; ends at 0x18811584 |
| 0x18811584 | 0x2 | uint8_t[2] | g_18811584 (guess, 2 flags) | 0 (zero) | sub_188071A0 | address taken in 188071a0; 0x18811584 and 0x18811585 |
| 0x18811585 | - | (inside object) | g_18811584 (guess, 2 flags)+0x1 | (inside object) | sub_188071A0 | inside a listed object |
| 0x18811588 | 0x38 | GuiDialogCallback[14] | DialogProcTable | 0 (zero) | EnableTooltipsExt (0x18802A80), SelectControl (0x188033A0), OpenDialog (0x188039F0), GuiEngine2_EventProc (0x18804B60), sub_18806380, sub_18806500, sub_18806BE0, sub_18806DA0, sub_18807470, CloseDialog (0x18807860) | procedure per dialog id (14 entries, guess from OpenedDialog) |
| 0x188115C0 | 0x4 | int32_t | g_188115C0 (guess) | 0 (zero) | GuiEngine2_EventProc (0x18804B60), sub_18806F30 | written by 18804b60 and 18806f30 |
| 0x188115C4 | 0x4B0 | int32_t[300] | CharWidths | 0 (zero) | sub_188040E0, sub_18806600, sub_18806910, sub_18806F30 | width per character; the next object starts at TextSlotUsed |
| 0x18811A74 | 0x50 | uint8_t[80] | TextSlotUsed | zero | SetText (0x188026C0), sub_18804820, Init (0x188075D0), CloseDialog (0x18807860) | 1 = slot in use |
| 0x18811AC4 | 0x38 | int32_t[14] | OpenedDialog | 0 (zero) | OpenDialog (0x188039F0), sub_18803C70, sub_18805FF0, sub_188061E0, sub_18806260, sub_18807470, Init (0x188075D0), CloseDialog (0x18807860) | dialog index + 1 per record id, 0 = closed; end pointer 0x18811AFC |
| 0x18811AF8 | - | (inside object) | OpenedDialog+0x34 | (inside object) | sub_18805FF0, sub_188061E0 | inside a listed object |
| 0x18811AFC | ? | unknown (guess) | g_18811AFC (guess) | - | sub_18803C70, sub_18806260, sub_18807470, CloseDialog (0x18807860) | unnamed, from use only |
| 0x18811B00 | 0x4 | uint32_t | EventDataLow | 0 (zero) | OpenDialog (0x188039F0), GuiEngine2_EventProc (0x18804B60) | low word of the event data (OpenDialog) |
| 0x18811B04 | 0x4 | uint32_t | EventDataHigh | 0 (zero) | OpenDialog (0x188039F0), GuiEngine2_EventProc (0x18804B60) | high word of the event data (OpenDialog) |
| 0x18811B08 | 0x4 | uint8_t * | GuiSetBase | 0 (zero) | SetText (0x188026C0), GetText (0x188028E0), SetTooltip (0x18802970), SetFontTemplate (0x188029B0), SetTooltipExt (0x18802A40), EnableTooltipsExt (0x18802A80), SetTooltipID (0x18802B30), EnableControl (0x18802BC0), SetControlVisibility (0x18802C80), SetUserLogoImage (0x18802D00), SetImages (0x18802D80), LockOwnerImage (0x18802E20), UnlockOwnerImage (0x18802FD0), EraseOwnerImage (0x18803070), SetSliderPosition (0x188031E0), GetSliderPosition (0x18803320), SelectControl (0x188033A0), ResetRadioGroup (0x188034F0), GetDialogRect (0x188035B0), SetDialogRect (0x18803630), MoveDialog (0x188036B0), GetWrapPosition (0x18803710), SetEditProperties (0x18803870), SetDlgToIgnore (0x18803920), OpenDialog (0x188039F0), sub_18803C70, sub_188040E0, GuiEngine2_EventProc (0x18804B60), sub_18805FF0, sub_188061E0, sub_18806260, sub_18806380, sub_18806500, sub_18806A40, sub_18806AF0, sub_18806BE0, sub_18806DA0, sub_18806EB0, sub_18806F30, IGuiEngine::ctor (0x18807220), IGuiEngine::dtor (0x18807270), sub_18807470, Init (0x188075D0), CloseDialog (0x18807860), sub_18808020, sub_18808350 | the dialog set object |
| 0x18811B0C | 0x4 | GuiControl * | CachedControl[0] = TooltipOwner (guess) | 0 (zero) | EnableTooltipsExt (0x18802A80), GuiEngine2_EventProc (0x18804B60), IGuiEngine::ctor (0x18807220), IGuiEngine::dtor (0x18807270), Init (0x188075D0), CloseDialog (0x18807860) | forgotten by CloseDialog |
| 0x18811B10 | 0x4 | GuiControl * | CachedControl[1] = FocusedControl (guess) | 0 (zero) | SetSliderPosition (0x188031E0), GuiEngine2_EventProc (0x18804B60), IGuiEngine::ctor (0x18807220), IGuiEngine::dtor (0x18807270), Init (0x188075D0), CloseDialog (0x18807860) | slider focus (guess) |
| 0x18811B14 | 0x4 | GuiControl * | CachedControl[2] = EditControl (guess) | 0 (zero) | SelectControl (0x188033A0), GuiEngine2_EventProc (0x18804B60), IGuiEngine::ctor (0x18807220), IGuiEngine::dtor (0x18807270), Init (0x188075D0), CloseDialog (0x18807860) | edit control of SelectControl (guess) |
| 0x18811B18 | 0x4 | GuiControl * | CachedControl[3] (guess) | 0 (zero) | GuiEngine2_EventProc (0x18804B60), IGuiEngine::ctor (0x18807220), IGuiEngine::dtor (0x18807270), Init (0x188075D0), CloseDialog (0x18807860) | forgotten by CloseDialog |
| 0x18811B1C | 0x4 | int32_t | g_18811B1C (guess) | 0 (zero) | GuiEngine2_EventProc (0x18804B60) | compared in 18804b60 |
| 0x18811B20 | 0x4 | char[] | OpenDialogBuffer (size unknown) | zero | OpenDialog (0x188039F0), sub_18806720, sub_18806800 | text scratch for OpenDialog; the size is not known, the next object is at 0x18811B24 |
| 0x18811B24 | 0x4 | uint32_t | ShadeColourB | 0 (zero) | sub_188040E0, InitShadeTables (0x188072D0) | fixed colour (InitShadeTables and users) |
| 0x18811B28 | 0x1 | uint8_t | EventInputFlag | 0 (zero) | GuiEngine2_EventProc (0x18804B60), IGuiEngine::ctor (0x18807220), IGuiEngine::dtor (0x18807270), Init (0x188075D0), EnableEventInput (0x188079D0) | stored as !enable by EnableEventInput |
| 0x18811B2C | 0x4C | void *[19] | FontHandles | 0 (zero) | sub_18804820, sub_18806600, IGuiEngine::ctor (0x18807220), IGuiEngine::dtor (0x18807270), Init (0x188075D0), sub_18807F80 | GDI font handles of the 19 templates; freed by 18807270 |
| 0x18811B78 | 0x4 | uint32_t | ShadeColourC | 0 (zero) | IGuiEngine::dtor (0x18807270), InitShadeTables (0x188072D0) | fixed colour; also the end of FontHandles |
| 0x18811B7C | 0x1 | uint8_t | g_18811B7C (guess) | 0 (zero) | sub_18807A00 | address taken in 18807a00 |
| 0x18811B7D | 0x1 | uint8_t | g_18811B7D (guess) | 0 (zero) | sub_18807A00 | address taken in 18807a00 |
| 0x18811B80 | 0x20 | uint16_t[16] | ShadeTableA | 0 (zero) | sub_188040E0, InitShadeTables (0x188072D0) | shade table of InitShadeTables |
| 0x18811BA0 | 0x20 | uint16_t[16] | ShadeTableB | 0 (zero) | sub_188040E0, InitShadeTables (0x188072D0) | shade table of InitShadeTables |
| 0x18811BC0 | 0x4 | uint32_t | ShadeColourA | 0 (zero) | sub_188040E0, InitShadeTables (0x188072D0) | fixed colour; the end of ShadeTableB |
| 0x18811BC4 | 0x1 | uint8_t | RedrawFlag | 0 (zero) | SetText (0x188026C0), SetFontTemplate (0x188029B0), SetUserLogoImage (0x18802D00), SetImages (0x18802D80), SetSliderPosition (0x188031E0), sub_18803C70, GuiEngine2_EventProc (0x18804B60), sub_18806380, Init (0x188075D0) | set to 1 by changes that need a redraw |
| 0x18811BC8 | 0x4 | void * | GuiHandle | 0 (zero) | SetText (0x188026C0), GetText (0x188028E0), SetTooltip (0x18802970), SetFontTemplate (0x188029B0), SetTooltipExt (0x18802A40), SetTooltipID (0x18802B30), EnableControl (0x18802BC0), SetControlVisibility (0x18802C80), SetUserLogoImage (0x18802D00), SetImages (0x18802D80), LockOwnerImage (0x18802E20), UnlockOwnerImage (0x18802FD0), EraseOwnerImage (0x18803070), SetSliderPosition (0x188031E0), GetSliderPosition (0x18803320), SelectControl (0x188033A0), ResetRadioGroup (0x188034F0), GetDialogRect (0x188035B0), SetDialogRect (0x18803630), MoveDialog (0x188036B0), GetWrapPosition (0x18803710), SetEditProperties (0x18803870), SetDlgToIgnore (0x18803920), OpenDialog (0x188039F0), sub_18803C70, sub_188040E0, GuiEngine2_EventProc (0x18804B60), sub_18806260, IGuiEngine::ctor (0x18807220), IGuiEngine::dtor (0x18807270), sub_18807470, Init (0x188075D0), CloseDialog (0x18807860), sub_18807BD0, TooltipWidget::ReleaseSurface (0x18807F20), sub_18808020, sub_18808350 | gfx engine that owns the surfaces |
| 0x18811BCC | 0x4 | void * | GuiOwner | 0 (zero) | SetText (0x188026C0), GetText (0x188028E0), SetTooltip (0x18802970), SetFontTemplate (0x188029B0), SetTooltipExt (0x18802A40), SetTooltipID (0x18802B30), EnableControl (0x18802BC0), SetControlVisibility (0x18802C80), SetUserLogoImage (0x18802D00), SetImages (0x18802D80), LockOwnerImage (0x18802E20), UnlockOwnerImage (0x18802FD0), EraseOwnerImage (0x18803070), SetSliderPosition (0x188031E0), GetSliderPosition (0x18803320), SelectControl (0x188033A0), ResetRadioGroup (0x188034F0), GetDialogRect (0x188035B0), SetDialogRect (0x18803630), MoveDialog (0x188036B0), GetWrapPosition (0x18803710), SetEditProperties (0x18803870), SetDlgToIgnore (0x18803920), OpenDialog (0x188039F0), sub_18803C70, sub_188040E0, sub_18806260, IGuiEngine::ctor (0x18807220), IGuiEngine::dtor (0x18807270), sub_18807470, Init (0x188075D0), CloseDialog (0x18807860) | owner object |
| 0x18811BD0 | 0x4 | GuiStatusCallback | StatusCallback | 0 (zero) | EnableControl (0x18802BC0), OpenDialog (0x188039F0), IGuiEngine::ctor (0x18807220), IGuiEngine::dtor (0x18807270), SetCtrlStatusCallback (0x18807460), sub_18807470 | null when none is set |
| 0x18811BD4 | 0x4 | int32_t | FontVariantFlag (guess) | 0 (zero) | sub_18804820, Init (0x188075D0) | set to 1 by Init for font kind 12 |
| 0x18811BD8 | 0x150 | TooltipWidget | ExtTooltip | ctor 0x18807B90: surfaceId 7, dialogId -1, text cleared, x..h not set (zero at load), pad144[0] 1, hasSurface 0, pad149 0, active 1, controlIndex -1 | SetTooltipExt (0x18802A40), EnableTooltipsExt (0x18802A80), sub_18804820, GuiEngine2_EventProc (0x18804B60), CloseDialog (0x18807860), sub_18807AC0 | ext tooltip record, see TooltipWidget.hpp |
| 0x18811BDC | - | (inside object) | ExtTooltip+0x4 dialogId | (inside object) | EnableTooltipsExt (0x18802A80), GuiEngine2_EventProc (0x18804B60), CloseDialog (0x18807860) | inside a listed object |
| 0x18811BE0 | - | (inside object) | ExtTooltip+0x8 text | (inside object) | sub_18804820, GuiEngine2_EventProc (0x18804B60) | inside a listed object |
| 0x18811D20 | - | (inside object) | ExtTooltip+0x148 hasSurface | (inside object) | EnableTooltipsExt (0x18802A80), GuiEngine2_EventProc (0x18804B60), CloseDialog (0x18807860) | inside a listed object |
| 0x18811D22 | - | (inside object) | ExtTooltip+0x14A active | (inside object) | EnableTooltipsExt (0x18802A80) | inside a listed object |
| 0x18811D28 | 0x1 | uint8_t | g_18811D28 (guess) | 0 (zero) | sub_18808560 | static init by thunk 0x18808560 (ecx = this byte); the ExtTooltip record ends at this address |
| 0x18811D29 | 0x1 | uint8_t | g_18811D29 (guess) | 0 (zero) | sub_18808520 | static init by thunk 0x18808520 (ecx = this byte) |
| 0x18811D30 | 0x150 | TooltipWidget | PlainTooltip | ctor 0x18807B50: surfaceId 10, dialogId -1, text cleared, x..h not set (zero at load), pad144[0] 1, hasSurface 0, pad149 0, active 1, controlIndex 0 (not set by the ctor) | SetTooltip (0x18802970), sub_18804820, GuiEngine2_EventProc (0x18804B60), sub_18807A80 | plain tooltip record, see TooltipWidget.hpp |
| 0x18811D38 | - | (inside object) | PlainTooltip+0x8 text | (inside object) | sub_18804820 | inside a listed object |
| 0x18811E78 | - | (inside object) | PlainTooltip+0x148 hasSurface | (inside object) | GuiEngine2_EventProc (0x18804B60) | inside a listed object |
| 0x18811E79 | - | (inside object) | PlainTooltip+0x149 pad149 (written: flag) | (inside object) | GuiEngine2_EventProc (0x18804B60) | inside a listed object |
| 0x18811E7C | 0x4 | int32_t | g_18811E7C (guess) | 0 (zero) | - | inside PlainTooltip+0x14C (controlIndex) by the 0x150 size; the _onexit-like code at 0x188086da also uses it: CONFLICT |
| 0x18811E80 | 0x4 | int32_t | g_18811E80 (guess) | 0 (zero) | - | saved _adjust_fdiv value (0x188086xx) |
| 0x18811E88 | 0x4 | void * | g_18811E88 (guess) | 0 (zero) | - | table pointer set by 0x188086xx (malloc of 0x80 bytes) |
| 0x18811E8C | 0x4 | void * | g_18811E8C (guess) | 0 (zero) | - | result of malloc(0x80) in 0x188086xx |

## Tooltip records (constructors)

Both records are set by the static initializers of the CRT list (0x1880B024 -> thunk 0x18807A80 -> ctor 0x18807B50 for PlainTooltip at 0x18811D30; 0x1880B028 -> thunk 0x18807AC0 -> ctor 0x18807B90 for ExtTooltip at 0x18811BD8). Both ctors clear the 0x12C-byte text at +0x08 (x..h are not written, so they stay zero), set `pad144[0]` = 1, `hasSurface` = 0, `pad149` = 0, `active` = 1 and `dialogId` = -1. The plain record gets `surfaceId` = 10; the ext record gets `surfaceId` = 7 and `controlIndex` = -1 (the plain ctor leaves `controlIndex` alone, so it stays 0).

## Not explained

- 0x18809F94..0x18809FBF: int32 values 1,1,1,1,8,16,16,16,1,6,1,1,1; no instruction in the reference list addresses them directly. 0x18809F9E is only a loop bound in Init (0x188075D0) and is not aligned to a record, so the loop's element size is unknown.
- Font set A (0x188092F0) is read by 0x18804820 but its use is not known (alternative templates, guess). Font records: +0x0C..+0x0F are three flag bytes plus a zero byte (0xFE = unset); record 0 of both sets has 0x75 0xC1 0xDB at +0x0C (stale value, not used by the code that reads it); +0x10..+0x1F are four int32 with values 2,2,1,1 in most records; +0x21 is a byte of meaning unknown (read by 0x18804820).
- 0x188092B0 table (16 int32): low halves are 0,2,1,1,2,0,0x24,0x26,0x25,0x25,0x26,0x26,0x10,0x12,0x11,0x11 and high halves are 0 or 2; the meaning is not known.
- 0x18811584, 0x18811585, 0x18811B7C, 0x18811B7D, 0x18811D28, 0x18811D29: single byte flags, only their addresses are taken or they are set; meaning unknown.
- Names without evidence: 0x1880B0D8, 0x1880B0DC, 0x188115C0, 0x18811B18 (CachedControl[3]), 0x18811B1C, 0x1880B7C0 (written only by 18804B60), 0x18811BD4 (FontVariantFlag, guess).
- 0x18811B20 OpenDialogBuffer: the size is not known; the next object starts at 0x18811B24.
- 0x18811AFC is the end pointer of OpenedDialog (14 entries), not an object.
- CONFLICT: 0x18811E7C is PlainTooltip+0x14C (controlIndex) by the 0x150 record size, but 0x188086DA uses it as a counter (CRT _onexit-like code). One of the two is wrong; the record size or the counter address needs checking in the disassembly.
- 0x18811E80, 0x18811E84..0x18811E87, 0x18811E88, 0x18811E8C..0x18811E8F: CRT bookkeeping of the code at 0x188086xx (guess); the code is not decoded here.
- 0x1880B570..0x1880B7C0 (about 75 scratch words, one per use in the blitter routines 0x18801000-0x18802720): named by use only; in the rebuild they are C++ variables in engine/guiengine/blit/ (asm blitters) or locals (C++ blitters); the DLL words are unused.
- 0x1880B7BC and 0x1880B7BD: address-only references in 0x18803970 (static init); no size known.
- The CRT list entries 0x18808826 (_initterm, guess from the call pattern) and the thunks 0x18808520 and 0x18808560: only the ctor of the tooltip is decoded; the two byte flags are set by the thunks but not decoded.
- Address-only references (size unknown, no access width): 0x18809F9E. The rows are shown with size '?'.


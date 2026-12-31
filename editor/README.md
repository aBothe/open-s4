# S4EditorRebuild

The map editor `Editor\S4Editor.exe` (MSVC 6, plain Win32, 0x445000 image end) rebuilt as C++.

While functions are being ported, `S4EditorRebuild.exe` starts the original editor and loads `S4EditorRebuild.dll`, which
replaces the rebuilt functions by a jump at their entry. The goal is an editor of its own that does not run `S4Editor.exe`;
`GfxEngine.dll` and `MapGenerator.dll` of the editor are the same files as the game's, which the game rebuild replaces.

## Build and run
    editor\build.cmd
    set S4REBUILD_EDITOR=<full path of S4Editor.exe>     (not needed when the two files lie next to it)
    build\editor\S4EditorRebuild.exe

`S4REBUILD_EDITOR_HOOKS=0` starts the original code, for comparison. The log is `S4EditorRebuild.log` next to the DLL.

## Standalone
`build\editor\S4EditorStandalone.exe` runs without `S4Editor.exe` (its code is `editor\standalone` and the same sources as
the DLL). Put it into the game's `Editor` folder and start it, or name `S4Editor.exe` in `S4REBUILD_EDITOR` to say where
that folder is. It starts itself a second time with Windows' compatibility setting `16BITCOLOR`, which the graphics engine
needs. Its menus, dialogs and strings are in `resources\LngSat00.rc` (English), its graphics engine is the game's
(`..\common\engine\gfxengine`, OpenGL, no DirectDraw DLL), and at start it puts the tool windows in a column at the left with the map
window beside it. The random map generator is the game's rebuilt one (`..\common\engine\mapgenerator`); cursors and artwork are read from
`GfxEngine.dll` as data. No DLL of the game is loaded. A larger map
window changes what the random tools make, in the original as well: compare maps at the same window size.
`editor\build.cmd standalone` builds it alone, without any file of the game; the nightly
(`.github\workflows\editor-nightly.yml`) does that. The log is `S4EditorStandalone.log` next to the exe.

## Layout
| Path | Content |
|---|---|
| `hooks\*.txt` | the replaced functions: `address \| replacement \| name`; `tools\gen_hooks.py` reads the expected bytes from the exe |
| `..\common\` | code shared with the game, linked as a static library |
| `src\` | the editor's own code |
| `tools\match_functions.py` | functions with the same instructions in `S4_Main.exe` |

## Where the code is
| Range | Content |
|---|---|
| 0x401000 - 0x42D650 | the editor, its `CGfxManager`; partly hooked, by area (`src\<area>`, `hooks\<area>.txt`) |
| 0x42D650 - 0x432700 | `game.lib` / `gfx.lib`: files, archive, packed format, cipher; hooked (files.txt, cipher.txt, packed_format.txt) |
| 0x432700 - 0x445000 | XML wrapper and old expat (replaced by `src\xml` on expat 2.11.0) and runtime glue |

## Common control styles
The rebuild activates version 6 of the common controls (`editor\resources\common_controls.manifest`,
`src\VisualStyles.cpp`), which the original does not do. It stays off while `dxwrapper.ini` next to `S4Editor.exe` has
`DDrawCompat = 1` (as shipped): that hook calls a window's old procedure directly and crashes on version 6 controls.
With `DDrawCompat = 0` the styles are on. Also in the original editor, the view rectangle of the minimap is not visible
with `DDrawCompat = 1`, and with 0 it shows but flickers, and the idle editor uses several times as much processor time.

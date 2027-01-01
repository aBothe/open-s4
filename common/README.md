# common

Code that the game and the map editor share. `build.cmd` and `CMakeLists.txt` compile every `.cpp` here into the game;
`editor\build.cmd` makes a static library of them, so the editor takes only what it uses.

| Folder | Content |
|---|---|
| `msvc6*`, `msvc6\`, `MsvcTm.hpp` | VC6's types and layouts: string, containers, exception data |
| `crt\` | runtime functions where MSVCRT.DLL differed from the UCRT, and the heap |
| `io\` | BaseLib's files (`CFile`, `CFileEx`, the list of open files), the `game.lib` / `gfx.lib` archive, cipher and packed format |
| `thrown\` | the file exception |
| `engine\` | the rebuilt graphics engine (`gfxengine\`, its interface and DirectDraw wrappers) and random map generator (`mapgenerator\`) |
| `util\` | checksum, heap helpers, the log line (each program defines `S4R_Log`), bounded text copies and formats (`BoundedText.hpp`; the unbounded C functions are banned by `BannedFunctions.hpp`), small helpers |

Rules: no game or editor state, no addresses of either exe in the code, and no header of the game.
Nothing here includes a header of `main\src`; the one thing a program has to supply is
`engine/GfxEngineHost.hpp` (each has its own under `src`): what the graphics engine needs from its program. The state of a library itself (the archive, the list of open files) is
here; a program that hooks such a family hooks all of it, so that only one copy of the state is in use. The `S4R_*` entry points stay with their functions: both exes use the same
calling conventions there, and each program has its own table of addresses.

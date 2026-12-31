# common

Code that the game and the map editor share. `build.cmd` and `CMakeLists.txt` compile every `.cpp` here into the game;
`editor\build.cmd` makes a static library of them, so the editor takes only what it uses.

| Folder | Content |
|---|---|
| `msvc6*`, `msvc6\`, `MsvcTm.hpp` | VC6's types and layouts: string, containers, exception data |
| `crt\` | runtime functions where MSVCRT.DLL differed from the UCRT, and the heap |
| `io\` | cipher and packed format |
| `util\` | checksum, heap helpers, small helpers |

Rules: no game or editor state, no addresses of either exe in the code, and no `s4.h` (the game's catch-all header).
Nothing here includes a header of `main\src`. The `S4R_*` entry points stay with their functions: both exes use the same
calling conventions there, and each program has its own table of addresses.

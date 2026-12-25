# Lua 3.2.1

The script library that `S4_Main.exe` links statically, taken from upstream and built into `S4Rebuild.dll`.

- Source: https://www.lua.org/ftp/lua-3.2.1.tar.gz
  (SHA-256 `00d156f5b0c99bf46ed2fc2471b2a4bc5762aee83a809ab87bd7ec9ccc6220ea`)
- Licence: `COPYRIGHT` (free use; altered sources must be marked as altered).
- Taken: `include/`, `src/*.[ch]`, `src/lib/lstrlib.c` and `src/lib/liolib.c`. Left out: `lmathlib`, `ldblib` and
  `linit` (the game links neither library), the stand-alone interpreter, `luac`, the documentation and the tests.

## Changes to upstream (marked `S4REBUILD` in the files)

`include/lua.h` and `src/lstate.c`: with `LUA_STATE_AT` defined, `lua_state` is the pointer at that address instead
of a variable of the library. The build sets it to the game's own `0x00A340E4`, so the rebuilt code and the game's
code see one current state. Without the define the sources behave as upstream.

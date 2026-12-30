# ddraw-timing

A timing shim for the game's DirectDraw wrapper. It measures how long `Blt`, `BltFast`, `Flip`, `GetDC`, `ReleaseDC`,
`Lock` and `Unlock` take per surface role, and logs the flags of every surface the game creates.

Status: a diagnostic for the original DirectDraw path. The rebuilt game draws its picture through OpenGL (`DEVELOPMENT.md`,
"OpenGL"), which does not use `Exe\ddraw.dll`, so this shim does not time the rebuilt picture. The original GfxEngine imports
`DDRAW.dll`, so the shim sees its calls in a run of the original game.

Files: `ddraw_timing.cpp` (the shim), `ddraw_timing.def` (the 22 exports with the original ordinals; 20 are forwarders to
`ddraw_wrap.dll`, `DirectDrawCreate` and `DirectDrawCreateEx` are hooked).

How it works: the shim is installed as `Exe\ddraw.dll`; the original wrapper (DirectX-Wrappers, which loads
`System32\ddraw.dll`) is kept next to it as `Exe\ddraw_wrap.dll`. After `DirectDrawCreate` the vtable of the returned
IDirectDraw object is patched in place (CreateSurface, QueryInterface); every surface it creates (and every
`GetAttachedSurface` / `QueryInterface` result) gets its vtable patched the same way. The timings are inclusive (wrapper plus
system ddraw). `S4T_PASSTHRU=1` leaves the vtables alone (overhead check).

Output: `Exe\ddraw_timing.log`, a table every 30 frames (a frame = a `Flip`, or a `Blt` to the primary surface): calls and
ms per frame per method and surface role, and every `Blt` split by destination, source and flags (`flags=0x8000` is
`DDBLT_KEYSRC`, a color-keyed blit), with the average source rectangle.

Build (32-bit, zig; `ziglang` from a venv):

    python -m ziglang c++ -target x86-windows-gnu -O2 -Wall -fno-exceptions -fno-rtti -fms-extensions -shared ^
        -o ddraw.dll tools\ddraw-timing\ddraw_timing.cpp tools\ddraw-timing\ddraw_timing.def -lkernel32

Install and run (always back up first, restore afterwards, also when the run fails):

1. `copy Exe\ddraw.dll Exe\ddraw.dll.bak-<date>` (SHA-256 of the original: `0acac8ca0d6951a1bfb8094ddae3f267212e445b75b81923a2b39fc413230131`) and `copy Exe\ddraw.dll Exe\ddraw_wrap.dll`.
2. Overwrite `Exe\ddraw.dll` with the shim (a plain copy over it; never delete or rename `ddraw.dll`).
3. `tools\test\mission.ps1 -Mission romans1 -Shots 1 -Name ddtime`; read `Exe\ddraw_timing.log`.
4. Copy the backup over `Exe\ddraw.dll` again, check the SHA-256, delete `Exe\ddraw_wrap.dll` and the log.

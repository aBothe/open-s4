# GfxEngine.dll: call chain from the DirectDraw import to IGfxEngine::InitEngine

Subject: `Exe\GfxEngine.dll` (image base 0x18C00000). The file differs from `Exe\GfxEngine orig.dll` only in one
resolution entry at 0x18C1068E, so the code analysed here is the same in both. Full annotated listing of every function
below: `gfxengine\docs\InitEngine-chain.asm.txt` (made with `tools\disasm.py`). Chain search: `tools\gfxchain.py`.

## Imports involved

| IAT slot | Import | Used by |
|---|---|---|
| 0x18C31008 | `DDRAW.dll!DirectDrawCreate` | thunk 0x18C2FEDC (`jmp [0x18C31008]`), the only reference to the slot |
| 0x18C31000 | `BB_Support.dll!BBSupportTracePrintF` | trace lines: every `GFX ENGINE: ...` message of InitEngine |

The thunk at 0x18C2FEDC is what the code calls. Nothing in the image references the IAT slot directly.

## The chain

Two routes lead from `InitEngine` to `DirectDrawCreate`. Both were found by the call-graph search and both were checked
in the listing.

```
IGfxEngine::InitEngine 0x18C05220                  (export, __stdcall, ret 0x3C)
 ├─ [software branch, if this+0x16 != 0]
 │    call 0x18C078B0  IsSoftwareRenderingAvailable (export, thiscall, ret 0)      at 0x18C05291
 │      call 0x18C01950  software DirectDraw creator (thiscall, ret 8)              at 0x18C079EA
 │        call 0x18C2FEDC  DDRAW DirectDrawCreate (import stub)                    at 0x18C01996
 └─ [after the checks, always]
      call 0x18C0F5F0  render-object setup (cdecl, ret 0)                           at 0x18C053D2
        call 0x18C0C5C0  hardware DirectDraw creator (cdecl, ret 0)                 at 0x18C0F69F
          call 0x18C2FEDC  DDRAW DirectDrawCreate (import stub)                    at 0x18C0C92F
```

Route 1 (software check, through 0x18C078B0) and route 2 (the render setup, through 0x18C0F5F0 and 0x18C0C5C0) are
both on the way to DirectDrawCreate. Route 2 is the one that creates the DirectDraw object used for the rendering setup.
Route 1 creates the software-check object (`new`, 0x76C bytes, stored at `0x18C664F4`) and passes it to 0x18C01950 as
`this`. Route 2 (0x18C0F5F0) frees whatever is stored at 0x18C664F4 and allocates the object again.

## Functions on the chain

| Address | Name | Convention (`rets.py`) | Size | Calls (direct) | Role |
|---|---|---|---|---|---|
| 0x18C05220 | `IGfxEngine::InitEngine` (export `?InitEngine@IGfxEngine@@QAG_NUSGfxRenderConfiguration@@_NAAH22@Z`) | stdcall, `ret 0x3C` (this + 40-byte config + bool + 3 int*) | 446 B | 0x18C10520, 0x18C07720, 0x18C078B0, 0x18C119D0, 0x18C0F350, 0x18C0F5F0 | Checks the render configuration, logs the results, picks the render path |
| 0x18C078B0 | `IGfxEngine::IsSoftwareRenderingAvailable` (export `?IsSoftwareRenderingAvailable@IGfxEngine@@AAE_NXZ`) | thiscall, `ret 0` | 398 B | 0x18C2FF00 (`new`, 0x76C bytes), 0x18C0EE50 (constructor), 0x18C01950 (with the new object as `this`) | SEH-protected (fs:[0] frame). Creates the software-check object if 0x18C664F4 is empty, stores it there, then runs the software DirectDraw check on it |
| 0x18C01950 | software DirectDraw creator (not exported) | thiscall (`mov esi, ecx`), `ret 8` | 1172 B | 0x18C2FEDC, 0x18C0FC80 | If the global DirectDraw pointer 0x18C40958 is already set it logs (0x18C386A0) and returns 3. Otherwise `DirectDrawCreate(NULL, this+4, NULL)`; a non-zero result is logged with 0x18C385F0 through 0x18C0FC80 and the function returns 3; zero continues at 0x18C019BF |
| 0x18C0F5F0 | render-object setup (not exported) | cdecl (`ret 0`, one argument at [esp+4]) | 390 B | 0x18C0EF70, 0x18C2FEE8, 0x18C2FF00, 0x18C0C5C0 | Frees the previous object at 0x18C664F4 (if any) and allocates a new one (0x76C bytes), then calls the hardware creator |
| 0x18C0C5C0 | hardware DirectDraw creator (not exported) | cdecl, `ret 0` | 2888 B | 0x18C2FEDC, 0x18C0FC80, many internal | If the global 0x18C40958 is set, it is copied to `this+4`; otherwise `DirectDrawCreate` runs at 0x18C0C92F into `this+4`, a non-zero result is logged with 0x18C385F0 through 0x18C0FC80 (the function returns 0), and zero stores `this+4` in the global 0x18C40958. The rest (about 1000 instructions) is not analysed in this document |
| 0x18C2FEDC | `DDRAW!DirectDrawCreate` stub | — | 6 B | IAT 0x18C31008 | Import stub |

Calls by the chain functions that are not on the chain (called from InitEngine, not on the DirectDraw path, not
disassembled here): 0x18C10520 (called first), 0x18C07720 (`IsHardwareRenderingAvailable`, export), 0x18C119D0, 0x18C0F350.

## What InitEngine does (from the listing)

1. Writes the default error `0x1B` to the first `int *` argument (`[ebx]`), copies the 40-byte render configuration
   to the global block at 0x18C38FC8 (`rep movsd`, 10 dwords).
2. Tests the flag byte at [esp+0x1F] (after the call to 0x18C10520; its meaning is not named here). If it is zero it
   calls 0x18C07720 (`IsHardwareRenderingAvailable`) and stores the result at this+0x17; otherwise it writes `0x17` to the
   out-parameter at [esp+0x48] and clears this+0x17.
3. If this+0x16 is set (software allowed) it calls 0x18C078B0 (route 1) and stores the result at this+0x18. Otherwise
   `0x16` is written to the out-parameter at [esp+0x44] and this+0x18 is cleared.
4. Logs the four capability lines through BBSupport: "Software-rendering is possible / not possible", "Hardware-rendering
   is possible / not possible", and the object-rendering lines (0x18C38834, 0x18C38864, 0x18C387F4, 0x18C387B0).
   If neither software nor hardware is possible it logs "No possible render setup found!" (0x18C38894) and returns 0.
5. Sets the flags at 0x18C3906B and 0x18C3907A (hardware object rendering), calls 0x18C119D0 and 0x18C0F350. If that
   fails it returns 0; otherwise it checks the requested configuration (logs "not available!" at 0x18C3876C
   and returns 0 when the requested mode is not possible).
6. Calls 0x18C0F5F0 (route 2) with `this`, then returns with the result of that call's setup (the function's `al`
   is the result of the last `test`, see the listing).

Error codes written to the out-parameters, as the listing shows them: `0x16` (software not allowed or not possible,
[esp+0x44]), `0x17` (the flag-byte branch, [esp+0x48]), and the object-rendering state in the `int *` at [ebx]: `0x1B`
(hardware object rendering not possible, also the initial value) or `0`. The codes are the game's own values; their
meaning is not verified against `GfxEngine orig.dll` error tables.

## Evidence and limits

- The chain was found by `tools\gfxchain.py` (extents by recursive descent, a jump is a call edge only when it leaves the
  extent; import stubs resolved through the IAT). Each edge was then checked by disassembly (listing above).
- Search result: exactly two simple paths from InitEngine to the DDRAW stub (see above).
- Not verified: the meaning of the `this` offsets (+0x15 ... +0x24) beyond what is shown in the listing; the internal
  behaviour of 0x18C0C5C0 after its DirectDraw call (about 1000 instructions, not analysed here).
- The export names are the game's C++ names (from the DLL export table); the names of the non-exported functions are
  roles given in this document, not names from the binary.

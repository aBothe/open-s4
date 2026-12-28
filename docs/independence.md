# Independence from the original exe and DLLs

## Game versions

Measured 2026-12-28 with `tools/mapaddresses.py`, statically only; nothing was run on the older build.

The older build is the vanilla Gold+ exe, 2.50.1508. Ours is Gold 2.50.1516. The engine DLLs of both
installations are byte-identical, so only the exe differs.

```
python -I tools/mapaddresses.py <S4_Main.exe 1516> <S4_Main.exe 1508> main/src --out map.txt
```

| Addresses used in the sources | Located by code matching | With inferred ones |
|---|---|---|
| Code (7147) | 95 % | 95 % |
| `.rdata` (1037) | 85 % | 98 % |
| `.data` (2794) | 84 % | 99 % |

"Inferred" means: between two located addresses that moved by the same distance. They are less certain.

About 80 of the hooked functions differ: the Mission CD 3 classes do not exist in 1508, many text and dialog
IDs are shifted (`0xEFC` is `0xEAA`), the savegame version check is `0x15` instead of `0x19`, and a few dozen
functions were changed slightly.

## Rules for constants and globals

- No exe address is compiled in as a plain number: a table per game version resolves it when the DLL loads.
  An exe without a table gets no hooks.
- A global in uninitialised memory becomes a variable of ours that starts as 0.
- Small values the game depends on (numbers, file names, configuration keys, format strings) are written in
  the code.
- Empty strings only replace debug and log text.
- Large tables (string tables, lookup tables) are read from the user's exe. No game data in bulk is stored in
  the repository.
- IDs that differ between versions go into a small enum or lookup per version.

## Steps

1. Address table per version; the reduced test set passes on 1516 and on 1508.
2. Wipe test: trap all original code outside the hooks and an allow list, to measure what still runs.
3. Port what is left and replace the STL instances by containers of the same layout.
4. Take over globals and constants by the rules above.
5. Run our own initialisers.
6. Real C++ classes with `virtual` methods, one hierarchy at a time.
7. Own executable, then own DLLs.

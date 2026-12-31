# Checklist for editor porting agents

Repository: `A:\gog-games\Settlers 4 Gold\Exe\decomp\rebuild`. Read `.claude\skills\s4-editor\SKILL.md` next to this file
and `.claude\skills\s4-coding\SKILL.md` before writing C++. Your C++ must do **exactly** what the original does,
including its bugs.

## You may
- read anything; write only your own new files under `editor\src\<your area>\` and your own `editor\hooks\<your area>.txt`.

## You may not
- change `main\src`, `editor\build.cmd`, `common\`, other areas, or any other shared file (say what you need
  changed instead); build, start the editor, run git, or start agents.

## Per function
1. Read `build\editor\listing\<address>.asm` to its last `ret`. The C in `build\editor\decompiled` is only a hint.
2. "same instructions in S4_Main.exe" other than "none": do not rewrite it; list it in your report.
3. CRT glue, import thunks, exception funclets and static initialisers: skip and list them.
4. Convention: `ecx` read before written = `this` (`__attribute__((thiscall))`); `ret N` = N/4 stack arguments; set what
   the callers read from `eax`. `jl`/`jg` are signed, `jb`/`ja` unsigned.
5. Unported callee: `editor::Original<...>(address)`. Global: `editor::OriginalGlobal<T>(address)`, collected in one header
   of your area. Imports (Windows, MSVCRT) are called by name. No inline assembly unless x87 results need it.
6. Name classes and functions from evidence (strings, imports, use). Unsure: say "guess" in the comment. Each function
   carries its address in a comment.
7. These are not reasons to skip a function:
   - An SEH frame (`fs:[0]`) is the compiler's cleanup of local objects (and `try`/`catch`). Write plain C++ whose local
     objects have destructors; do not reproduce the frame.
   - A jump table: read it from the exe with `python -I` and `pefile` (read only), e.g.
     `pe.get_data(address - 0x400000, 4 * count)`.
   - `call 0x44455C` is the compiler's float-to-int conversion (truncates). Where x87 precision can change the result,
     keep the original instructions as inline asm with the listing as a comment.
   - A large function: take the time and do it block by block.
8. A function you still cannot do correctly (unclear types or convention): leave it out and say why. A missing function
   costs nothing; a wrong one breaks the editor.

## Messages
Do not write a constant for a message or notification code: use `WindowMessage`, `ControlMessage` or `NotificationCode`
(`editor\src\<name>.hpp`, written qualified) and add the value there if it is missing.

## Mistakes made before: check each function for them
- Stack offsets move with every `push`: recount `esp` before naming an argument, above all for calls inside a function.
  `push a; push b; call` passes `b` first. A swapped pair or a reversed copy compiles and passes the tests.
- A `bool` return sets only `al`. When the original sets all of `eax` (`mov eax, 1` / `xor eax, eax`), return `int32_t`.
- Call something a bug of the original only after you have recounted the stack offsets of that place.

## Report
Functions ported and hooked (count and addresses), skipped with reason, what you guessed, what the build needs (new
sources to move to `common\`, include paths). Do not claim it compiles: you have not built it.

## Control ids

One enum per dialog in `editor\src\controls` (`DestroyPartiesControl::Party1`), because the same number means different things in different dialogs. Add the members a new port needs; the dialog layouts are the `RT_DIALOG` resources of `Editor\LngSat01.dll`. Use `IDOK` and `IDCANCEL` for 1 and 2. The enums are unscoped: member names must not collide.

# Checklist for editor porting agents

Repository: `A:\gog-games\Settlers 4 Gold\Exe\decomp\rebuild`. Read `.claude\skills\s4-editor\SKILL.md` next to this file
and `.claude\skills\s4-coding\SKILL.md` before writing C++. Your C++ must do **exactly** what the original does,
including its bugs.

## You may
- read anything; write only your own new files under `editor\src\<your area>\` and your own `editor\hooks\<your area>.txt`.

## You may not
- change `main\src`, `editor\build.cmd`, `editor\shared.txt`, other areas, or any other shared file (say what you need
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
7. A function you cannot do correctly (SEH frames, jump table you cannot follow, unclear types): leave it out and say why.
   A missing function costs nothing; a wrong one breaks the editor.

## Report
Functions ported and hooked (count and addresses), skipped with reason, what you guessed, what the build needs (new
`shared.txt` entries, include paths). Do not claim it compiles: you have not built it.

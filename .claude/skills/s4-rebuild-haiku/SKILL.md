---
name: s4-rebuild-haiku
description: Step-by-step version of s4-rebuild for Claude Haiku - convert one class family of S4Rebuild to real C++ classes, move a global or constant into the sources, or port one remaining function. Use only when running as Haiku; other models use s4-rebuild.
allowed-tools: Agent
---

# S4Rebuild, short version

`S4_Main.exe` and its DLLs are rewritten in C++. The aim now: the rebuild uses none of their code and none of their
memory. Your C++ must do **exactly** what the original does, including its bugs.

Repository: `A:\gog-games\Settlers 4 Gold\Exe\decomp\rebuild`. Full rules: `.claude\skills\s4-rebuild\SKILL.md`.
**Before writing C++, read `.claude\skills\s4-coding\SKILL.md`.**

## Always
1. Run build and Python commands with the **PowerShell** tool (`python -I`), absolute paths.
2. Read before you write: the class header, the `.cpp`, the callers.
3. Never guess an address, offset, slot or `ret` size. Read it with a tool.
4. If another agent gave you the task: do not build, start the game or run git, and change only your own lines in
   `main\src\dllmain.cpp` and other shared files. Do not spawn agents.
5. Say what you really did. "Not built" is an answer; a guess is not.

## Task A: convert a class family to real C++ classes
1. Find the whole family and its slots:
```powershell
python -I tools\rtti.py  "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe" BuildingInfo
python -I tools\vtcmp.py "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe" CBuildingInfo
```
2. Search `main\src` for each of these, and write down the hits:
- the vtable addresses, `vtable`, `SetVtableOnly`, `VFUNC`, `void ***`
- `RTDynamicCast` whose source type is your family
- `new`, `game_new`, `Construct`, `memset` / `memcpy` over an object, save and load functions
3. Convert **all** of the family or **nothing**:
- `virtual` methods in the original slot order; `override` in the subclasses;
- real constructor and destructor, no vtable member, no vtable store;
- a `RTDynamicCast` on your objects **will fail** now: replace it with a virtual method or a type id that accepts the
  same classes;
- a global object: `alignas(8) static uint8_t s_storage[N];` (`alignas` on declaration and definition) plus placement
  new. A constructor without a hook row is added to `CONSTRUCTORS` in `tools\gen_initialisers.py`, then run
  `python -I tools\gen_initialisers.py "<exe>"`. Never edit `InitialiserList.inc` yourself;
- a hook thunk calling a virtual member:
```cpp
CC_THISCALL void S4R_CFoo_Run(game::CFoo *self) { self->game::CFoo::Run(); S4R_NO_TAIL_JUMP(); }
```
- `static_assert(sizeof(...))` and `offsetof` for members.
4. Search again for every name you removed. Keep line endings.
5. Report: classes done, files changed, anything you are not sure of.

If you cannot finish, undo your own edits and report why.

## Task B: move a global or constant into the sources
- Read its size and all its users first. Move the whole structure, never a part.
- A constant: copy the value from the exe (read it with pefile), give it a name in its owner.
- A global: a `static` member or variable of its owner, zero or with the exe's start value.
- No dynamic initialiser: only constant initialisers, or raw storage plus placement new.

## Task C: port one function
Only when the task names it. Use `tools\disasm.py`, `rets.py`, `dllfuncs.py`. Check: real function start; read to the
last `ret`; `ret N` / 4 = stack arguments; `ecx` used before written = member; `jl`/`jg` signed, `jb`/`ja` unsigned.
The five hook bytes come from the binary with pefile. If you meet an offset that disagrees with the header, x87 code
or a jump table you cannot follow: stop and report.

## When you work alone (not as an agent)
Build, check and test as in `s4-rebuild` ("Build and check", "Test"), commit on `main` with
`Co-Authored-By: Claude Haiku 5.5 <noreply@anthropic.com>`, push. Never commit `Save\` or `dev.txt`.

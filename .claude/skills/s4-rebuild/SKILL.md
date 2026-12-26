---
name: s4-rebuild
description: Rebuild (decompile to C++) functions of S4_Main.exe (The Settlers IV Gold, V2.50.1516) into the S4Rebuild hook DLL in Exe\decomp\rebuild. Use when asked to decompile, rewrite, rebuild or hook a function or subsystem of the game, to analyse its disassembly, or to test the rebuilt DLL.
allowed-tools: Agent
---

# S4Rebuild: rewriting S4_Main.exe in C++

Project: this repository, `Exe\decomp\rebuild\` in the game folder (the game is two levels up: `A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe`;
paths below starting with `Exe\`, `Config\` or `Log\` are relative to the game folder, the others to the repository).
Read `docs/development.md` first ("Source files": the layout and where each file's details are; "Documentation": the other documents). The bugs found so far are in `BUGS.md`.

## Agents
Agents (the Agent tool) may always be used with this skill, without asking first. Tell an agent to report only (no edits,
no game starts) and verify its key claims in the disassembly (see "Porting methodology").

## Shell: always PowerShell for build and test
- Run every build, test and tool command through the PowerShell tool, never Bash: `build.cmd`, `tools\test\*.ps1`,
  `tools\checkrets.py`, the Python tools, the screenshot and log checks. Use Bash only for `git`.
- Write the commands in PowerShell syntax from the start: `cmd /c .\build.cmd`, `Get-Process`, `Get-Content`,
  `Select-String`, `Copy-Item`, `Set-Content -Encoding ascii` for the config. No `&&`, no `$(...)`, no `/tmp` paths.
- Build: `$env:PYTHON = '<scratchpad>\venv\Scripts\python.exe'; cmd /c .\build.cmd` in the repository folder.
  The venv (pefile, capstone, ziglang) lives in the session scratchpad; create it with
  `python -m venv` and `pip install pefile capstone ziglang` if it is missing.
- Python tools: `& $env:PYTHON -I tools\disasm.py ...` (the `-I` flag stays).

## How it works
- `S4Rebuild.exe` starts `S4_Main.exe` suspended and injects `S4Rebuild.dll` (CreateRemoteThread + LoadLibraryA).
  The DLL loads before the CRT static initializers run, so those can be hooked too.
- `src\dllmain.cpp` `kHooks[]`: `{original address, {first 5 bytes}, replacement, name}`. The DLL checks the
  5 bytes, then writes `E9 rel32` at the original entry. `S4REBUILD=0` installs nothing (original runs).
- S4_Main has no relocations: game globals and functions are fixed addresses. Globals are declared with their owner,
  not in `src\s4.h` (see "Globals: owned by their class" below); original functions stay in `src\s4.h` or their owner
  (`GAME_VAR`, function pointer macros, `VFUNC(obj, i)` for virtual calls). Imports are named in `msvc6_crt.h`, `msvc6_msvcp.h`,
  `BBSupportImports.h`, `Win32Imports.h`, `GameDllImports.h` and the `engine\` classes; do not write `IAT_PTR` casts elsewhere.
- Log: `Exe\S4Rebuild.log`; game trace: `Log\TraceNNN.txt`.

## Namespaces: every class and struct has one
Always assign a namespace to every class and struct you add or touch in `src`. No exceptions, including small
helper structs in a `.cpp` file.
- Layers (dependencies point down only: a lower layer never includes a higher one):
  base (`msvc6`, `util`, `io`, `config`) -> engine (`engine` interfaces, `resources` managers) -> add-ons (`addons`)
  -> simulation (`game::ecosector`, `game::movement`, `game::animals`, `game::roles`, `game::savegame`) -> scripting
  (`game::script`) -> networking (`game::net`) -> UI and flow (`game::states`).
- One namespace per folder, named after it. The eco-sector classes are in `game::ecosector` (see below).
- Roles (`game/roles/`, namespace `game::roles`): the shared layer stays at the top of the folder and is included by the
  families, never the other way round: `ISettlerRole`, `ISelectableSettlerRole`, `RoleEvent`, `RoleConstants`, `GoalTable`,
  and the building and pile interfaces `IBuildingRole`, `IPileRole`. The families are subfolders with one namespace each:
  `game/roles/settlers/` -> `game::roles::settlers` (settler roles: the vtable has the settler-role base step 0x458F20 in slot 4),
  `game/roles/buildings/` -> `game::roles::buildings` (building roles, derived from IBuildingRole),
  `game/roles/piles/` -> `game::roles::piles` (pile roles, derived from IPileRole). A family header includes the shared
  layer by its path (`"game/roles/ISettlerRole.hpp"`); the shared layer never includes a family header. Classify a role
  by its vtable shape, not by its catalog name (CHJBRole, slot 4 = 0x458F20, is a settler role).
- Target subgroups, by responsibility (one class per file; a group never depends on a more specific one):
  - `io::file`: opening, reading and seeking files through the game's file system: `CFile`, `CFileEx`, `CFileSystem`,
    `FileLookup`, `FileExists`.
  - `io::archive`: reading game archives such as `game.lib`: `CLibraryArchive`.
  - `io::stream`: byte streams in memory or to a string: `CMemStream`, `COStrStream`.
  - `io::codec`: transforming bytes, ciphers and the packed format: `Cipher`, `PackedDecoder`, `PackedEncoder`,
    `PackedSort`.
  - `io::chunk`: the chunked map and save format, built on the groups above: `CMapFile` (and its parts), `ChunkRecord`.
  - Other folders are split the same way when they mix responsibilities (for example `game::states` for menus and the
    in-game HUD, `game::script` for the Lua bindings and the command tables).
- The subgroup moves are separate batches, after the `game` batches are merged, one move per commit.
- Use the namespace of the folder the class lives in: `engine/` -> `engine`, `io/` -> `io`, `config/` -> `config`,
  `addons/` -> `addons`, `util/` -> `util`, `resources/` -> `resources`, `game/` -> `game`, `game/ecosector/` -> `game::ecosector`, `game/net/` -> `game::net`,
  `game/states/` -> `game::states`; its subgroups: `game::states::menus` (main menu, load game, tutorial, credits, the
  small menu states), `game::states::campaigns` (single player and Three Races, Dark Tribe), `game::states::addons`
  (the Add-On and Mission CD menus and briefings; some of their files are in `game/states/campaigns/`),
  `game::states::game` (CStateGame and its parts). Inside `game::states` a name from
  the outer `game` or `addons` is written `::game::` / `::addons::` (a shadowing rule of the move).
- MSVC runtime and ABI mirrors (MSVCRT and MSVCP60 layouts, EH records) go in `msvc6`.
- Anything else gets a namespace that names its purpose (e.g. `hooks` for the DLL's hook table). Ask before
  inventing a new top-level namespace for a whole folder.
- Put the whole class and its out-of-line definitions inside the namespace block. Do not forward-declare a class
  at file scope (`class X;`) when it lives in a namespace: the global one is a different type and shadows the real one.
- Verify with `build.cmd` (see step 4). A namespace error shows up as "undeclared identifier" or "reference is ambiguous".

## Globals: owned by their class
- A game global whose type is a class is a singleton object at a fixed address. Declare it in the class's own header
  as an accessor, and nothing else:
  ```cpp
  class CLibraryArchive {
  public:
      static CLibraryArchive &Instance() { return *reinterpret_cast<CLibraryArchive *>(0x00A32D10); }
  };
  ```
  Use `Instance()` for the object. Never use a function-local `static` (the game constructs the object at its fixed
  address and the rebuild must not create a second one), and never a free `g_` variable of the class type.
- The address is written once, in that accessor. A global that is a pointer stored at an address gets a separate
  accessor that returns the pointer (`static T *Current()`), so the object and the pointer are not confused (the
  `g_libraryManager` crash came from exactly that).
- A global that is not a class (a flag, a counter, a table) is declared with its owner: a `static` member of the
  class that uses it, or a named constant in the owner's header (`GAME_VAR` in that header, not in `s4.h`).
- A file uses a global by including its owner's header. `s4.h` declares a global only while it is used by several
  folders and has no owner yet; move it out when the owner is known.
- Batch trims apply this rule to the globals of the folder they work on.

## Using-directives and includes: include what you use
- No `using namespace` in any header. Headers spell names with their namespace (`game::ecosector::supply::CBuildingSupplyPriority`).
  A `using` declaration (`using game::ecosector::supply::CBuildingSupplyPriority;`) is allowed only inside a `.cpp`, at file scope or in
  a function.
- `src\s4.h` is not an umbrella: no `using namespace` lines and no list of every class. It keeps only what almost every
  file needs (the MSVC ABI basics, the common game globals). Trimming it is planned; do not add to it.
- A `.cpp` includes the headers of the classes it uses, by path (`"game/CEcoSector.hpp"`). Do not rely on an include
  from another header to bring a class in.
- A global's owner header is included only by a file that calls the global's accessor (`Instance()`, `Current()`) or
  names the type. A file that only receives the pointer from a call (a function parameter, a return value) does not
  include the owner header; it needs only the type name, and a forward declaration if that is enough.
- A per-folder header (e.g. `game/roles/RoleTypes.hpp`) is allowed only when most files of that folder need most of
  what it declares. It is not the default; do not add one for a folder just to save includes.

## Constants: name the game values, keep the arithmetic
- Give a name (a `#define` or `constexpr` at the top of the file) to a value that means something in the game or in the
  control flow: a probability or threshold, a kind or object id, a flag, a mode or state number, a tick period, a
  special-case value, a game address (`GAME_VAR`), a vtable slot.
- Keep the arithmetic as literal numbers: shifts (`>> 4`), offsets into structs and records (`+0x20`), sizes of records
  and entries (`* 42`), bit masks used only for bit operations (`& 0xF`), and small bias or loop terms (`- 2`, `+ 2`,
  `% 6`, `< 5`). Name a mask only when it is a game flag (`CELL_FLAG_BLOCKED`).
- When the original code uses a number as an address or a constant, keep its comment with the original address.
- Extract shared constants per folder or scope: when two or more files of one folder (or one class family, e.g.
  the settler roles in `game\roles\`) use the same game address, vtable slot, flag or table layout, move it into one
  `<folder>\<Scope>Constants.hpp` (e.g. `game\roles\RoleConstants.hpp`) that they include. Keep a name in the
  file that uses it alone; keep per-class event types and states in that class's `.cpp`. When adding a constant
  to a file, first check the folder's constants header and the other files in the folder for the same value.

## Typed pointers: names, not offsets, for every type (now and later)
- When a pointer's type is known (a class or struct from `src`, such as `ObjectBase *`, `MovingEntity *`,
  `CGameSettings *`, `game::movement::CWalking *`), read and write its fields by name, not by `*(T *)(p + 0xNN)`.
  A new type counts as soon as its header exists, even if it is still a guess.
- Pin every named offset with a `static_assert(offsetof(...) == 0xNN)` in the header, so a wrong name fails to compile.
- Arithmetic on a typed pointer scales by `sizeof`. `typed + 0x1E` compiles and silently reads the wrong address
  (this broke the hunt map once). Offsets past the type's size stay bytes: cast to `uint8_t *` or `char *` first,
  and comment which owner the field belongs to (for example `+0x2A: the next object of the list (not in Building)`).
- Check every `+ N` on a pointer that you convert from a raw address: a raw `void *` or `char *` that gets a type
  changes what `+ N` means.
- When a type is introduced or extended, sweep its folder and the callers for raw offsets on pointers of that type,
  and convert the ones the type covers. Leave the rest as bytes and list them in the commit message.
- When the meaning of a field is not known, name it after its use (`job`, `walker`, `previousListId`) and
  say in the comment where the name comes from; rename it when the meaning is known.
- Verify each conversion with the build (no new errors), `checkrets.py`, and a short seed-trace comparison of the
  hunt map with the affected hooks skipped and on.

## References instead of pointers, where reasonable
- Declare a parameter, local or return value as a reference (`T &`, `const T &` when it is only read) when it always
  names an object: it is never null, it is not reseated, and nobody takes ownership of it. Examples: the object a
  helper works on (`void ReleaseMapCell(ObjectBase &object)`), a list element inside a loop body, an accessor of an
  object at a fixed address (`Instance()`).
- Keep a pointer when null is a valid value or is checked, when the variable is reseated (list walks such as
  `node = node->listNext`), when it is stored in a game structure or global, when it owns the object (`new` / delete,
  scalar deleting destructors), for arrays and byte arithmetic, and for `void *` or untyped memory.
- Check the original before converting: a `test reg, reg` on the argument, or a caller that passes 0, means pointer.
- Hook entry points (`S4R_*` thunks) and function pointer types for original or virtual calls keep the signature of
  the binary, with pointers. A thunk dereferences into the member or helper that takes the reference.
- Apply it to new code and to the functions you touch; do not sweep other files only for this.

## Workflow for a new function
**Nested functions:** always rewrite the nested functions too. When a function calls original helpers of its own
subsystem (the functions it calls that are part of the same work: a file lookup's helpers, a Lua command's
handler lists, a check's sub-check), rewrite those in the same change, one after the other, each with its hook.
Stop only at a function that is outside the subsystem or that is part of the external API (the Lua C API, BaseLib's
imports, the GUI and graphics engines), and list those as the boundary in the header comment of the source file. Do not leave a rewritten
function calling a nested original that could be rewritten.

1. **Analyse.** Tools in `Exe\decomp\rebuild\tools\` (Python needs `pefile`, `capstone`; run with `-I`):
   - `disasm.py <exe> <start> <end>` - disassembly with string and IAT annotations (start and end are separate args)
   - `rets.py <exe> <addr>...` - `ret N` of each function (stack cleanup = calling convention); `tbl:addr,n` dumps a vtable
   - `findstr.py <exe> <text>...`, `findptr.py <exe> <hexvalue>...`, `strs.py`, `funcinfo.py`, `pedis.py`
   - `vtcmp.py <exe> <class>...` - the vtables of a class and its subclasses side by side; says per slot whether a direct
     call is safe (`DIRECT`: one body) or the slot is overridden (`virtual`). Run it before replacing a `VFUNC` call.
   - `ghidra.ps1 <Script.java> <log> <args>` - headless, read-only Ghidra on `Exe\decomp\S4.gpr`:
     `Decomp.java` (decompile with callees), `Listing.java`, `Xrefs.java` / `XrefsAll.java` (callers), `Strs.java`,
     `Funcs.java <out> <start> <end>` (the functions of an address range with size, `ret` size and callers).
     Ghidra misses calls through jumps and dead code: scan `.text` for `E8`/`E9` rel32 to a target as well.
     `JAVA_HOME` / `GHIDRA_HOME` override the install paths.
   Ghidra's C is a guide only; the instruction listing is authoritative (argument order, `ret` size, inlined
   `std::string` code, EH state numbers).
2. **Write C++** (MSVC ABI, original class names from RTTI: `tools\rtti.py`) in the matching `src\<folder>\*.cpp`, the same folders as the class headers (new subsystem = new file; `build.cmd` finds every `.cpp` below `main\src`). Comment each function with its original address.
   Name rebuilt functions `S4R_*`; give a still-original one a single named, typed declaration with its address in a comment.
   A new class gets its own `src\<folder>\<ClassName>.hpp`, in a namespace (see "Namespaces" above), in the folder of its area (`engine`, `io`, `config`,
   `resources`, `addons`, `game`, `game\states`; see the top of `s4.h`, a new area gets a new folder): include
   guard, `#include "msvc6.h"` and the headers it needs by their path from `src` (`"io/CFileEx.hpp"`), the class
   and its `S4R_<Class>_*` hook entry points. Add it to the class includes in `s4.h`.
   **Classes rule:** before writing, search the RTTI (`tools\rtti.py <exe>`, filter by the subsystem's name) for the
   class the function belongs to. If RTTI has one (the vtable, or the function is one of its vtable slots or is
   called with `this` of that class), write a class: `src\<folder>\<ClassName>.hpp` with the named members (offsets
   checked by `static_assert(offsetof ...)`), the member functions, and `S4R_<Class>_*` thunks for the hooks; name the
   hook after the class (`"CEcoSector::Push"`). Do not leave such functions as free `S4R_Something` on `char *self`.
   Objects without RTTI of their own (global managers, helper structs) get a class or struct as well, named after
   their job and marked in the header comment as a guess. Group the functions of one class in one `.cpp`.
   **Unnamed classes are allowed:** when the original has no class name for the object (no RTTI, no string, no
   known owner), the class may stay unnamed in the original. Give it a name after its job (a guess), mark it as a guess
   in the header comment with the vtable or the constructor it comes from, and rename it when the real name is known.
   Such a class is still a class in a namespace, with its own file pair, and its functions are not free `S4R_` functions.
   **Member functions rule:** always try to make a rebuilt function a member of its class, not a free function. A
   function that takes `this`, reads or writes the object's fields, or is a vtable slot or called with the object's
   `this` is a member (its hook thunk is `S4R_<Class>_<Name>`, and the member is declared in the class header). When
   the function does not use `this` (a static helper, a table lookup, a thunk over a global), still try the class first:
   make it a `static` member when it belongs to the class's job, and declare it in the class header. Use a free function
   only when no class owns it, and say so in the file's header comment. Adding a member to an existing class is the
   default; a new class is only needed when no class fits.
   **Members by symbol rule:** always try to add class members and methods, so that rebuilt code reaches an object's data
   through code symbols, never through raw offsets. When the original reads or writes a field at a fixed offset of an
   object (`mov eax, [ecx + 0x20]`), declare the field as a named member of the class (with its offset and size in a
   comment, and a `static_assert` on `offsetof` where the layout is known) and access it by that name; when the field is
   read through a call or needs a check, add a getter or setter method and use that. Object layout that is still unknown
   is recorded in the class header's comment, not hidden in a numeric literal in the function body. Table constants
   (a global array, a stride) may stay as named constants in the `.cpp`'s anonymous namespace, but the object they index
   gets a type.
   **File naming rule:** a `.cpp` is named after the class it contains (`CEcoSector.cpp`, next to `CEcoSector.hpp`), one class
   per `.cpp` and per `.hpp`; never put several classes in one file, and extract the class of a new function into its own
   file when its file holds another class. A large class may be split as `<Class>_<Part>.cpp` (`CStateGame_Input.cpp`).
   Free functions that belong to no class (the startup code, the save list) go into a descriptively named file; helper
   classes without a game counterpart (`SUShortVector`, `CTraceRing`) into `util\`, the network session into `game
et\`.
   `build.cmd` compiles every `.cpp` below `main\src`, so a new file needs no entry anywhere.
3. **Hook.** Add a `kHooks` line; take the 5 expected bytes from the exe with pefile, never type them by hand.
   Replace calls from already rebuilt code to the original with direct calls to the new function.
4. **Build:** `build.cmd` (zig cc, `-target x86-windows-gnu`; `ziglang` Python package works).
   Then check the stack cleanup of all hooks: `tools\checkrets.py S4_Main.exe build\S4Rebuild.dll` (must report 0 mismatches).
   If zig is not on PATH, set `PYTHON` to a Python that has `ziglang`, `pefile` and `capstone`.
5. **Install and test:** copy `build\S4Rebuild.dll` next to `S4_Main.exe` and follow "Testing rules" below.
6. **Document:** the header comment of the source file; open items in `docs/open-points.md`; the bug list (below).

## Porting methodology: checks before a function is written
- Confirm the start address. A window that begins mid-instruction gives a wrong listing: step back to the previous
  boundary and disassemble again. Two windows can disagree (0x434930 is a plain `ret 8`; the copy is at 0x4348F0 and
  0x434940), so the start is confirmed by a second window, not by one listing.
- Read the body to its last `ret`, not only the prologue. A getter can hide a side effect at its end (a call, a store
  to a global).
- Take the convention from `ret N` and from the call sites: the first pushed argument is the last parameter. Check the
  argument order at each caller before writing the signature.
- Check every field offset against the class header and its `static_assert`s. When an offset conflicts with the
  header (the military slot 6 port: `+4` read as a vector begin where the header names it `serial`), stop that function,
  write the conflict in the class header comment, and port the next one. Do not guess a layout to get the port done.
- A cast to an original address states the callee's convention, and nothing checks it: read the callee's first
  instructions (`ecx` used before written = `CC_THISCALL`, pass the object). `AddObjectRecord` called the thiscall
  `0x41A2A0` without its pile for months. `& $env:PYTHON -I tools\checkcalls.py "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe"` checks every
  such cast; run it after adding one (its header lists the known harmless hits).
- An unmapped callee is called through its original address with an ORIG cast, named by its address and what is known
  about it (`((void (CC_THISCALL *)(void *, int32_t, int32_t))0x00432AE0)(this, difference, 0);`). Do not port a
  callee only to port its caller.
- A subagent's mapping of callees is a read-only report: verify its key claims (the `ret` size, the arithmetic) in
  the disassembly before relying on them.
- Each hook's 5 expected bytes come from the exe with pefile. Labels in `kHooks` contain no commas.
- **Pointer global or array: decide from the listing before writing the access.** An address holds either the data
  itself or a pointer to the data, and the two ports compile equally well:
  - `mov reg, [addr]`, then `[reg + idx*4]`: `addr` holds a **pointer**. Read it, then index the value.
  - `[idx*4 + addr]` or `[reg + addr]`: `addr` is the **array base**. Index the address.

  | Spelling | What it reads |
  |---|---|
  | `GAME_VAR(T *, addr)[i]`, `(*reinterpret_cast<T **>(addr))[i]` | through the pointer stored at `addr` |
  | `reinterpret_cast<T *>(addr)[i]`, `((T *)addr)[i]` | the array at `addr` |

  Using the second row for a pointer global reads whatever globals lie behind `addr`. `CLandAnimal::TargetSearch`
  (`0x681E04`) and the slave role's `SameCellRecord` (`0x681DFC`) did this, the second behind a
  `#define CELL_RECORD_TABLE` that hid the address.
- **Use the owner's accessor, not the address.** For the map grids that is `game::map::Landscape::Get()` (`CellFlags()`,
  `StepFlags()`, `TileIds()`, `CellWords()`, `TerritoryIndex()`, ...). An accessor fixes the number of dereferences in one
  place. A new pointer global gets an accessor that returns the pointer's value; do not alias its address with a
  `#define` or `constexpr` (`..._TABLE`, `..._PTR`).
- **Sweep before the build**, casts and named addresses included, over the files you touched:
  `rg -n "(reinterpret_cast<[^<>]*\*>\s*\(|\(\s*(const )?[\w:]+ ?\*\s*\))\s*(0x[0-9A-Fa-f]+[uU]?|[A-Z][A-Z0-9_]{5,}|k[A-Z]\w+)\s*\)*\s*\[" main/src`
  and `rg -n "GAME_VAR\([^)]*\*\*, *0x[0-9A-Fa-f]+\)\[" main/src`. A hit is not a bug by itself (fixed arrays match
  too): for each, find the address in the listing (`tools\findptr.py`, `tools\disasm.py`) and apply the rule above.
- **A passing test does not clear this.** Both bugs above passed `checkrets`, the seed traces and the route tests;
  storage slot 11 and military slot 27 had the same fault in branches no route reached. The listing is the check.
- A port that reads a global only in one branch is checked on a route that takes that branch, or the branch is
  named as unverified in the commit message.

## Checks from batches 16 to 28: what the thunk table does not show
- Compare the signedness of every bound. A `jl` / `jg` in the listing is a signed compare, `jb` / `ja` unsigned. The
  rebuilt bound must use the same type: a `uint32_t row` with `row >= 5` disagrees with `jl` for a negative row.
  CEcoManager::TableEntry was unsigned and was corrected to a signed compare (batch 26); TableByteB5A already had it.
- Read the member's source against the disassembly at the same address, not only the thunk's name. A thunk can be
  named after a member that does something else. Compare the callees, the stores (vtable, flag bytes) and the order.
- Scalar deleting destructors share one shape: `push esi; mov esi, ecx; call <body>; test byte [esp+8], 1; je; push
  esi; call <delete>; mov eax, esi; ret 4`. The body call and the bit-0 test are the two facts to confirm. CFileEx,
  CAnimal, ExtraCD and CGameState all matched; CGameState writes its base vtable directly and calls no body.
- Do not hook a CRT or allocator helper as if it were a member. `0x5AFEF6` is the operator delete used by every class
  (the OPERATOR_DELETE macros in the sources); `0x5B062E` is `free`. Hooking them changes every free in the game. A
  shared helper like that stays original and is called by its address.
- A `printf`-style trace is checked through its format strings: the push of each string address must match the source
  text exactly (CAITaskForce::CheckGlobalCount, 0x66002C and 0x65FFF0). The trace function is called by address.
- A field-stride check: `lea` chains that compute `eax * 549 * 8` are `player * 0x1128`, the CStatistic stride. Write the
  product out before trusting the offset.
- A thunk is counted only when its header is included in `dllmain.cpp`. Batches 20 and 22 failed to build because the
  header for the new thunk was missing; the build error names the missing symbol, so add the include and rebuild.
- Before a batch is registered, `tools/checkrets.py` must report 0 mismatches on the new hook bytes. The bytes are the
  first five bytes at the address; a thunk that starts with `mov eax, [esp+4]` has `8B 44 24 04` and one more byte.
- Entries that are not members (the GFX, WINSOCK, MSVCP and MSVCRT imports, the SIMPLENET data) are skipped by
  `find_thunks.py`; they are not part of the rebuild.

## Generalizing same-behaving code: shared helpers, not copies
- When two or more rebuilt functions run the same instructions with the same callees, the block goes into one helper
  in the shared header of their group (`game/roles/buildings/BuildingConstants.hpp` for the building roles). The eye
  catcher, storage and production slot 5 ports all had the level image (0x586770 into the out block at +0x68..+0x74)
  and the record loop (0x41A2A0 for each listed object whose byte +0x49 is 1); these are `StoreLevelImage` and
  `AddListedRecords` there.
- Only identical behavior is shared. Similar-looking blocks that differ in one step (a bound, an extra check, an order of
  calls) stay separate, or take that difference as a parameter, and the difference is written in the comment.
- A helper keeps the original's order of side effects. The production slot 5 port calls the level image before the
  base animation (0x429930), and that order is part of the behavior, not a detail of the layout.
- Name the helper by what the game does, not by the caller that first needed it. Take the state the block reads as
  explicit parameters (the role, the list pointers, the out block) rather than reaching into the caller's fields.
- A header of helpers holds functions and macros only. A new type still gets its own header (one type per header).
- Refactor the existing callers in the same commit that adds the helper. Build and run checkrets; the hook count must
  not change and the mismatch count must stay 0. A refactor is not an addition: it does not count toward the batch of
  three.
- Do not share across groups to save a few lines. Roles of different groups (the military role and the building
  roles) share a helper only when the same code is in both and the names still fit.

## Turning a virtual call into a direct one
- Only when `tools\vtcmp.py` says the slot has one body in the whole family (DIRECT).
- **A `void` slot may still return something.** A body can leave a result in eax that no type declares and a caller of the
  original reads (`CEffects::PopRing`'s record reaches GfxEngine through `UpdateCells`; inlining it crashed GfxEngine).
  The member called directly is `__attribute__((noinline))`, and a caller that passes the result on returns it.
- The wrapper gets a row in `main\src\WrapperId.hpp` and starts like the others (see `WrapperTrace.hpp`): it counts the
  call (`$env:S4R_DEFINES='-DS4R_COUNT_WRAPPERS=1'`, logged at detach) and keeps the raw vtable call for
  `S4REBUILD_SKIP` of the slot's hook or of `wrapper:Class::CallName`, both before the member call.
  `-DS4R_COMPARE_EXE=0` compiles the vtable branches out (the final switch).

## Testing rules

- **Lua** is the upstream library in `dependencies\lua-3.2.1`, not the exe's copy. Never name a `lua::` entry hook in
  `S4REBUILD_SKIP`: original callers would then run the exe's library with another heap on the same state. After script
  or Lua changes, load tutorial 12 (`S4REBUILD_MAP`) with `S4REBUILD_LUACHECK=1` and expect `errors caught 4 of 4`,
  `ok 1782 bad 0` and `functions ok 170 bad 0`.
Test scripts in `tools\test\` (PowerShell; they find the game from their own location and write screenshots,
config backups and copied logs to `build\test\`, which git ignores). They follow the rules below:
- `run.ps1 [-Original] [-KeepRunning] [-Shot n]` - check that the game is not running, back up `Config\*.cfg`,
  copy the built DLL and launcher next to the game, start it and wait for the main menu.
- `menu.ps1 -Mission romans1|vikings1|mayans1 [-Original]` - from the main menu into that mission.
- `mission.ps1 -Mission m [-Original] [-Shots 4] [-Name n]` - a whole run with screenshots `n-<sec>.png`
  seconds after the game start; closes the game and restores the config even when something fails.
- `seedrun.ps1 -Mission m -Skip "hook,hook"` - two short seed-trace runs (all hooks / those left out), compared. `-Skip` and `S4REBUILD_SKIP` match the FULL kHooks name, the whole text in quotes in src\dllmain.cpp, e.g. `"CTiling::BuildBlocks (0x5202F0; cdecl; no arguments)"`; a short name matches nothing and the run is then the rebuilt code against itself. Check the log line "N left out by S4REBUILD_SKIP=..." with N = the hooks you named. A skip removes the address hook only: a routine that other rebuilt code calls directly still runs rebuilt. The map is started with `S4REBUILD_MAP` (no menu clicks); `-Menu` clicks through the main menu instead. The two routes gave identical traces (romans1 6/6, vikings1 6/6, mayans1 6/6).
- `savetest.ps1 -Name n [-Original]` - a mission, ctrl+S after 3 s, the quick save copied to `build\test\n.exe` and removed from `Save\` again (stops if a `QuickSave.exe` exists: that would be the user's). To load a save in the
  original: main menu "Spiel laden" 630,394, then single player saves 555,190, the first entry 360,120, OK 700,548.
- `loadtest.ps1 [-Save saveR] [-Original] [-FixedWaits]` - copies `build\test\<Save>.exe` (from savetest) into `Save\`
  as `S4RLoadTest.exe`, loads it through "Spiel laden", screenshots and log copy, removes it again. `-FixedWaits` for
  runs with `S4REBUILD_SKIP` of the load states (their log lines are missing then); `-DeleteBeforeOk` removes the
  save before OK to test the loader's error path.
- `emu\priority_selftest.py` - offline differential test of CBuildingSupplyPriority (with its map helpers), CGoodTransportPriority and the priority functions of CEcoSector: the exe and the
  built DLL in a CPU emulator (pefile, unicorn; no game is started), original against hooked. Run it after changing those files.
- `selection.ps1 [-Skip "hook,hook"]` - mouse test of the in-game input handlers on romans1 1 (box select, group store and recall, move order, building select, working area, placement, demolish); screenshots `build\test\selection-<n>-<stage>.png`. Run it after changes to CInputProcessor and look at the screenshots.
- `click.ps1 -X -Y [-WaitFor text] [-Shot n]`, `input.ps1 -Seq "key:1B;wheel:-120;ldrag:x1,y1,x2,y2"`, `"down:11;key:53;up:11"` = ctrl+S (key codes
  in hex) - single inputs to the running game. `common.ps1` holds the paths, button positions, `Stop-Game`,
  `Restore-Config` and `Save-Screenshot`.

Safety and the user's files:
- Do not start the game while the user is playing: check `Get-Process S4_Main` first and stop if it runs.
- Close the game from the test script: `CloseMainWindow`, `WaitForExit(20000)`, kill only as a last resort.
- Back up `Config\*.cfg` before a run and restore it afterwards (the game rewrites them), also when the run
  fails (`try`/`finally`). A test setting such as `LandscapeHardware = 0` is changed only inside that backup window.
- Never remove or rename `Exe\ddraw.dll` (the DirectDraw wrapper): without it the game stops with
  "not able to initialize 3d rendering". Do not modify game files; patches go in the DLL.
- If the user interacts with the game during a test, ask before drawing conclusions about exits or input.

Batch rule (every three additions):
- Test after every 3 new rebuilt functions, not after each one. The reduced set, in this order: `savetest.ps1 -Name n`,
  `loadtest.ps1 -Save n -Name m` (alone, nothing else running), `seedrun.ps1 -Mission romans1`,
  `seedrun.ps1 -Mission dark-test`, `random-map.ps1`, with `$env:S4REBUILD_COUNT='1'`.
- Pass: no `C0000005` in `Exe\S4Rebuild.log` and a normal exit of each step. Known noise: "TIMEOUT waiting for
  'starting the game'" and the first-chance `CRASH exception 0xE06D7363`.
- Use `dark-test` for residence buildings (load `1-dark-test.map` through the env var).

Keep runs short:
- In a mission, take screenshots or traces a few seconds (about 3-5 s) after "starting the game", not 20 s or
  more. This applies to runs of the original (`S4REBUILD=0`) as well.
- Seed traces: `S4REBUILD_TRACESEED=10` and about 5 s of play (a line every 10 ticks) instead of long runs.
- Menu clicks wait for the next screen's log line (`click.ps1 -WaitFor`), not a fixed time. Only the original
  writes no such lines; there use fixed waits (start 3 s, then 2.5 s per click).

Comparing with the original:
- Compare each change with an `S4REBUILD=0` run (or `S4REBUILD_SKIP=<hook names>` for a group of hooks) with
  the same clicks and the same timing, and look at both screenshots before calling a difference a regression.
- Simulation: rebuilt vs skipped hooks must give identical "tick N: seed ..." lines; a mission without input is
  deterministic (checked: Romans 1, Vikings 1, Mayans 1).

Pitfalls of the test scripts:
- Pink landscape (flat FF B6 FF) in the first seconds of a mission is normal on this machine, in the original
  too (Vikings 1 at 4 s: identical in both); it fills in later (clean at 23 s). Judge rendering only against an
  original run with the same timing. In rebuilt runs with screenshots in the menus it stayed pink for 23 s
  (not tried with the original), so leave `-MenuShots` out when judging the landscape.
- `System.Windows.Forms.Screen` keeps the screen size from its first use in a PowerShell process (a first
  screenshot in the 800x600 menu made later in-game ones 800x600 crops); `Save-Screenshot` reads the size with
  GetSystemMetrics on every call instead.
- PowerShell variable names ignore case: `$s` overwrites `$S`.
- Build from PowerShell (`cmd /c .\build.cmd`); from the Bash tool it silently does nothing. After each run
  check "N of N rebuilt functions installed" in `Exe\S4Rebuild.log`.
- The pink water with hardware landscape rendering happens in the original too (docs/known-issues.md).

## MSVC6 ABI in C++ (`src\msvc6.h`, `src\s4.h`)
- Compiled with `zig clang --target=i686-pc-windows-msvc -fexceptions -fcxx-exceptions -fno-rtti`, linked with zig's MinGW tools;
  `src\runtime.cpp` supplies `new`/`delete` (the game's), `_purecall` and `__chkstk`.
- A rebuilt state is a C++ class derived from `CGameState`; hook thunks (`S4R_STATE_THUNKS`) call its members
  qualified, so the original factory, constructor and vtable slots can all be redirected.
- Events: `CEvn_Event` (inline constructor as VC6 expands it) and `CEvn_Logic` (vtable import 0x5C10AC, 0x20 bytes);
  some places use the imported constructor `??0CEvn_Event@@QAE@IIIE@Z` instead (`CEvn_Logic::FromImport`).
- Large structs passed by value (e.g. the 0x9A70-byte statistics copy to 0x4A42A0) work as POD structs: clang
  copies them to the stack and the thiscall callee pops them.
- `CC_THISCALL` (this in ECX, callee pops), `CC_STDCALL`, `CC_CDECL`. Check every `ret N`.
- `std::string` = `MsvcString` {allocator byte, ptr, len, res}, 16 bytes; refcount byte at `ptr[-1]`.
  `std::wstring` = `MsvcWString` (same layout). Drive them only through MSVCP60 imports via the game's IAT
  (`MsvcString_Construct`, `MsvcString_Destroy`, `MSVCP60_*`).
- A function returning `std::string` takes a hidden out pointer: declare it explicitly as the first argument.
- Strings by value: pass the struct; clang copies it to the stack as MSVC does; the callee destroys it.
- C++ exception frames of the original: write an unwind action as `msvc6::UnwindGuard` (`src\UnwindGuard.hpp`; `Dismiss()`
  on success for a half-built object), a catch block as `try`/`catch`. Older code emulates `catch(...)` with an SEH frame

  (`winmain.cpp`, `S4R_CatchAllHandler` in `CConfigManager.cpp`): record {next, handler, jmpbuf}, `fs:0`, RtlUnwind,
  `__builtin_setjmp/longjmp`, and register the handler with `__asm__(".safeseh _Name")`.
- Inlined C++ objects (e.g. BaseLib file classes) are laid out byte for byte as structs with the original vtables.

## Bugs of the original: always report them
Whenever analysis shows a bug, quirk, dead code or misleading message in the original:
1. Keep the original behaviour in the rebuild (unless the user asks for a fix) and mark it with a comment
   such as `/* bug of the original kept: ... */`.
2. Add a row to the table in `Exe\decomp\rebuild\BUGS.md`
   (number, function and address, finding, `kept` / `fixed` / `not rebuilt`). Verify claims against the
   binary (strings with `findstr.py`, references with `Xrefs.java`) before writing them down.
3. Mention new findings in the reply to the user.
Differences introduced by the rebuild itself go in `docs/rebuild-differences.md`, not in the bug list.

## Addresses and offsets: use the known symbol, not the raw number
- Before writing a raw game address (`GAME_VAR(..., 0x009A4134)`, a call target, a table base) or a raw field offset
  (`[ecx + 0x41B0]`, `+ 0x30`), check whether it already has a symbol:
  - a field or class member of the object's type in its header (grep the class header and `static_assert`s for the offset);
  - a named global or constant in the owner's `<Scope>Constants.hpp`, or a `GAME_VAR` name in another file of the folder;
  - a function, method or thunk that already reaches the data (the getter or setter of that table, a rebuilt member);
  - a symbol of the game or a DLL, as shown by `disasm.py` annotations (`GfxEngine.dll!?Convert...`), or in `kHooks` labels.
- If a symbol exists, use it, and keep the address in a comment only where the symbol's comment does not already give it.
- If no symbol exists, add one (a named member, a getter, or a constant) and say in the comment where the name comes from.
  Do not add a new raw literal to a function body when a name for the same address is already in the repo.
- Grep the repo for the address and the offset (`rg -n "0x009A4134|0x41B0"`) before writing them, and again before the
  commit, so a second copy of a known address does not slip in.

## Finding code
- Linear disassembly with `disasm.py` stops at data inside `.text`; disassemble with capstone `skipdata = True` to cover all of it.
- Ghidra has no functions in parts of 0x52xxxx-0x57xxxx (in-game GUI dialog procedures): find their start by the
  `mov eax, fs:[0]` prologue at a 16-byte boundary, and jump tables by reading the dwords after `jmp [eax*4 + table]`.
- An event's type is the dword after the `CEvn_Event` vtable store; a constant stored to `[esp + big offset]` right
  before `SendAMessage` is usually the EH state, not the type.

## Known landmarks
- Single player: CStateLocalType 0x4D4560, CStateCampaign3X3 0x4C2A10, CStateBriefing 0x4C0EB0, CStateGame 0x4C4850
  (Run 0x4C54A0, game end 0x4C5B90, HandleEvent 0x4C75F0 and the tick CGameRun::Run 0x4E5030 rebuilt), CStateEndStatistic 0x4C3ED0; in-game Extras 0x56F1D0,
  quit confirmation 0x564390. Button coordinates (menus 800x600): Single Player 630,254; Three Races 440,170;
  Romans 1 297,164; Vikings 1 507,124; Mayans 1 257,404; OK 700,548; in game (1280x1024) Extras 20,62. Clicks should not wait a fixed time: `click.ps1 -WaitFor "<log text of the next screen>"` waits for that line (then 300 ms), e.g. "single player state created", "three races campaign state created", "briefing state created", "starting the game"; `tools\test\menu.ps1` does the whole path into a mission in about 5 s.
- CStateGame::HandleEvent: unhandled events return false (0x4C9EFB); many key cases end at 0x4C92A8 (Tab check, else unhandled). Event types 0x191-0x1E8 and 0x1389-0x13BC go to the GUI controller at this+0xB0. The trace ring is at *0x65D588 (0x41EDD0 returns the next 0x18-byte entry, NULL when off). In-game input tests: `tools\test\input.ps1 -Seq "key:1B;wheel:-120;ldrag:x1,y1,x2,y2;rdrag:..."` works (unlike clicks on the Extras icon).
- Simulation checks: `S4REBUILD_SKIP=<hook names>` + `S4REBUILD_TRACESEED=10` (short runs, see "Testing rules"), a mission without input is deterministic; compare the "tick N: seed ..." log lines (`tools\test\seedrun.ps1 -Mission m -Skip ...` runs and compares both). Build from PowerShell (`$env:PYTHON=...; cmd /c .\build.cmd`): started from the Bash tool, build.cmd silently does nothing, so check the "N of N rebuilt functions installed" count.
- Render (`CGameStateHandler_Render.cpp`): render configuration at 0x7B9398 (`SGfxRenderConfiguration`, 0x28 bytes, by value to GfxEngine), resolution table 0x665B40; GfxEngine traces "Requested render configuration" for each InitEngine / RebuildRenderEnvironment, so compare `Log\TraceNNN.txt` of a rebuilt and an original run. GfxEngine map callbacks are `__fastcall` (`CC_FASTCALL`).
- Sound (`CSoundManager.cpp`): CSoundManager at `g_pMusic` (0x4F3380-0x4F4E50), ISoundEngine of SoundEngine.dll at `g_pSoundEngine`; GUI sounds 0x5723D0; Update 0x4F4C60 per tick. Audio cannot be heard in tests: check the engine handles with a temporary `S4R_Log` instead.
- Graphics files (`CGfxManager.cpp`): CGfxManager at `g_pGfxManager` (0x583AA0-0x587EA0); its trace lines "GfxManager.cpp: Enabling / Disabling GfxFile n" in `Log\TraceNNN.txt` give the load order to compare with an original run.
- Game settings (`CGameSettings.cpp`, CGameType.cpp): `CGameSettings` at `CGameSettings::Current()` (0x4ED920-0x4EFF60); LoadMap 0x4EE590 fills the briefing texts (+0x320..+0x350), so compare briefing screenshots (`mission.ps1 -MenuShots`) with the original.
- Files (`CFile.cpp`): CFile (0x588EF0-0x5890E0) and CFileEx (0x589F50-0x58A6B0; `this` = the IFileEx subobject at
  +0x50) are rebuilt; call `S4R_CFile_*` / `S4R_CFileEx_*` from rebuilt code. The archive (file system object at
  0xA32D10) and BaseLib's tracked fopen (0x59ED00) are original. Errors are thrown as CBBFileException through the
  game's `_CxxThrowException` (0x5B0280, throw info 0x60D930).
- Save game (`CSavegame.cpp`, WriteSave 0x4E5D10): the chunks are written by the original parts.
- Load Game (`CStateLoadGame.cpp`): CStateLoadType 0x4CB930 (dialog 5), CStateLoadGame 0x4CAB50 (dialog 6), the save list
  0x4CB080 (table 0x7B6618, count 0x7B65F8, chosen name 0x7B65FC; also rebuilt after each in-game save) are rebuilt;
  the loader 0x4D5C50 too (`S4R_LoadSave`). Log lines "load type state created", "load game state created", "loading save", "loading failed".
  `catch (T&)` bodies read the caught object from `CatchTypeFrame::thrown` (a copy), not from the thrown object.
- Tick (`CGameRun.cpp`): the seed trace line also has a checksum of the statistics object (0x795938, 0x9A70 bytes)
  and the player colours (0x7D1410). The camera (0x4E4BD0) is x87 code copied instruction by instruction; compare
  the FPU instruction sequences of the built DLL with the original's (capstone) after changing it.
- WinMain 0x582800; CGameStateHandler::Init 0x4EADF0; main loop tick 0x4EAB90; main menu state 0x4D4A40.
- Config manager: `GetConfig` 0x5994E0, `g_pConfig` 0xA32A34. Vtable slots: 3 GetInt, 5 GetString, 6 GetEntry,
  9 Save, 12 Register, 16 LoadFile. Config variables: `src\config\configvars.inc` (generated by
  `tools\cfgvars.py` + `cfgvars2.py` + `gen_configvars.py`; do not edit by hand).
- `Config\Video.cfg` = section `ADVGAMESETTINGS`; `ShowVideos` value at 0x7B8E28 (`g_cfgPlayIntro`).

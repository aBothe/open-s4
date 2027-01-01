---
name: s4-coding
description: C++ coding rules of S4Rebuild (classes, members, namespaces, globals, constants, typed pointers, ABI, traps that compile but break the game). Use before writing, editing, refactoring or reviewing any C++ in main\src of Exe\decomp\rebuild; also covers naming unnamed fields, offsets and functions from evidence (decode, rename, clarify PlayerWordXXX, +0x1234, FUN_xxxx; naming.md); the s4-rebuild skill relies on it.
---

# S4Rebuild C++ coding rules

These rules say how the code in `main\src` is written. How to analyse, hook, test and commit is in the `s4-rebuild` skill.
The rebuilt code does **exactly** what the original does, including its bugs. It is moving away from the original
binaries (`s4-rebuild`, "The goal"): prefer real C++ to anything that reaches into the exe or a DLL.

Apply the rules to new code and to the functions you touch. Do not sweep other files only for style.

## Names, files, namespaces
- One type per header: each top-level class, struct, union or enum gets its own header, named after it. Its typedefs,
  constants, inline helpers and `static_assert`s live with it.
- One class per `.cpp`, named after the class (`CEcoSector.cpp` next to `CEcoSector.hpp`). A large class may be split as
  `<Class>_<Part>.cpp` (`CStateGame_Input.cpp`). Free functions that belong to no class go into a descriptively named
  file; helper classes without a game counterpart (`SUShortVector`, `CTraceRing`) into `util\`, the network session into
  `game\net\`. `build.cmd` compiles every `.cpp` below `main\src`, so a new file needs no entry anywhere. Code the map editor uses too lies in
`common\` (rules in `common\README.md`: no game state, no include of `main\src`).
- Do not abbreviate where a full word is possible (`CellRectangle`). Names from the game (RTTI), a library or an API, and
  `i`, `x`, `y`, stay.
- Original class names come from RTTI (`tools\rtti.py`).
- Comment each rebuilt function with its original address, calling convention, arguments and `ret` size, for example
  `/* 0x4FDF10 (thiscall, one argument: the index; ret 4; returns al) */`. Mistakes here have been frequent, so this is
  kept even where the signature seems to say it.

## Expressive names, few comments
Names carry the meaning, so that the code reads as the game's logic without commentary.
- Name members, functions, parameters, variables, constants and types after what they hold or do in the game
  (`PlayerKind1ByOwnerTotal`, `ReleaseMapCell`), not after their place or type (`PlayerWordE3C`, `value2`, `DoSlot5`).
  Where a comment would explain a line or a block, first try a better name or a small named helper.
- The comment an item normally needs is its origin: the original address of a function, global or table (for a function
  with its convention, see above). Do not repeat what the name, the type or a `static_assert` already says (offset, size,
  "returns the count").
- Comment only what the code cannot say:
  - a guessed or unknown meaning: one line saying so and what the name rests on;
  - a reason or a surprise: an order of side effects that matters, a hidden `eax` result, an unchecked index range;
  - a bug of the original kept, and the listing above x87 code;
  - in a file header: the rewrite boundary (the originals that are still called) and why a function is free.
- A name is not a place to guess: without evidence, a neutral name (`job`, `previousListId`) and its one-line note are
  better than a confident wrong name. `naming.md` says how to find the evidence.

### Every class and struct has a namespace
No exceptions, including small helper structs in a `.cpp` file.
- Layers (dependencies point down only: a lower layer never includes a higher one):
  base (`msvc6`, `util`, `io`, `config`) -> engine (`engine` interfaces, `resources` managers) -> add-ons (`addons`)
  -> simulation (`game::ecosector`, `game::movement`, `game::animals`, `game::roles`, `game::savegame`) -> scripting
  (`game::script`) -> networking (`game::net`) -> UI and flow (`game::states`).
- Use the namespace of the folder the class lives in: `engine/` -> `engine`, `game/ecosector/` -> `game::ecosector`,
  `game/states/` -> `game::states`, and so on. `game::states` has subgroups: `menus` (main menu, load game, tutorial,
  credits, the small menu states), `campaigns` (single player and Three Races, Dark Tribe), `addons` (the Add-On and
  Mission CD menus and briefings; some of their files are in `game/states/campaigns/`), `game` (CStateGame and its parts).
  Inside `game::states` a name from the outer `game` or `addons` is written `::game::` / `::addons::`.
- `io` is split by responsibility (one class per file; a group never depends on a more specific one):
  `io::file` (file access through the game's file system), `io::archive` (game archives), `io::stream` (byte streams),
  `io::codec` (ciphers and the packed format), `io::chunk` (chunked map and save format). Split other folders the same
  way when they mix responsibilities. A subgroup move is its own batch, one move per commit.
- Roles (`game/roles/`, `game::roles`): the shared layer stays at the top of the folder (`ISettlerRole`,
  `ISelectableSettlerRole`, `RoleEvent`, `RoleConstants`, `GoalTable`, `IBuildingRole`, `IPileRole`) and never includes a
  family header. The families are subfolders with one namespace each: `settlers/` (the vtable has the settler-role base
  step 0x458F20 in slot 4), `buildings/` (derived from IBuildingRole), `piles/` (derived from IPileRole). A family header
  includes the shared layer by its path (`"game/roles/ISettlerRole.hpp"`). Classify a role by its vtable shape, not by
  its catalog name.
- MSVC runtime and ABI mirrors (MSVCRT and MSVCP60 layouts, EH records) go in `msvc6`.
- Anything else gets a namespace that names its purpose (e.g. `hooks`). Ask before inventing a new top-level namespace
  for a whole folder.
- Put the whole class and its out-of-line definitions inside the namespace block. Do not forward-declare a namespaced
  class at file scope (`class X;`): the global one is a different type and shadows the real one.
- A namespace error shows up in the build as "undeclared identifier" or "reference is ambiguous".

## Functions belong to classes
- **Find the class first.** Search the RTTI (`tools\rtti.py <exe>`) for the class the function belongs to. It does if it
  is a vtable slot of the class or is called with `this` of that class.
- A function that takes `this`, reads or writes the object's fields, or is a vtable slot is a **member**, declared in the
  class header, with the hook thunk `S4R_<Class>_<Name>` and the hook named `"<Class>::<Name>"`. Do not leave it as a free
  `S4R_Something` on `char *self`.
- A function without `this` that belongs to the class's job is a `static` member. Use a free function only when no class
  owns it, and say so in the file's header comment. A helper that no class owns (copy, fill, search in memory) goes in
  namespace `util`.
- Adding a member to an existing class is the default; make a new class only when none fits. An object without RTTI
  (global managers, helper structs) still gets a class in a namespace with its own file pair: name it after its job, mark
  the name as a guess in the header comment with the vtable or constructor it comes from.
- A new class header is `main\src\<folder>\<ClassName>.hpp`, in the folder of its area: `#pragma once` (never an include guard),
  `#include "msvc6.h"` and the headers it needs, the class and its hook entry points.
- A rebuilt function that is not yet a member is named `S4R_*`. A still-original one gets a single named, typed
  declaration with its address in a comment.

## Members, not offsets
- Object data is reached through code symbols: named members and methods. When the original reads or writes a field at a
  fixed offset (`mov eax, [ecx + 0x20]`), declare the field in the class and pin it with
  `static_assert(offsetof(Class, field) == 0xNN)`. A getter or setter does the reading when it needs a call or a check.
- Table constants (a global array's address, a stride) may stay named constants in the `.cpp`'s anonymous namespace, but
  the object they index gets a type.
- A field whose meaning is not known gets a neutral member named after its use (`job`, `walker`, `previousListId`).
  Unknown layout is recorded in the class header's comment.
- A type counts as soon as its header exists, even if it is still a guess. When a type is introduced or extended, convert
  the raw offsets it covers in its folder and callers, and list the ones left in the commit message.
- `offsetof` only in `static_assert`: never `offsetof(...)` arithmetic in place of an offset.
- Fields with a fixed set of values are enum-typed (`ObjectBase::flags`, the per-kind views of `type`).
- Flags are tested and set with `HasFlag`, `HasNoFlag`, `AddFlag`, `RemoveFlag`, not with casts and masks.
- **Typed pointer arithmetic scales by `sizeof`.** `typed + 0x1E` compiles and silently reads the wrong address (this has
  crashed maps). Offsets past the type's size stay bytes: cast to `uint8_t *` or `char *` first, and comment which object
  the field belongs to. When a raw `void *` or `char *` gets a type, check every `+ N` on it; grep for `Current() +`,
  `Instance() +` and `[`.
- Verify a conversion from offsets to members with the build, `checkrets.py` and a seed-trace comparison with a build
  from before the change (see the `s4-test` skill).
- Repeated record arithmetic (`this + 0x112C + 0x1128 * (p - 1)`) becomes one helper (`Record(p)`); check the index base.

### Tables indexed by an id
An expression like `GAME_VAR(int32_t, kEcoSectorCells + 4u * id) += 1` becomes a table class and an element struct:
- First look for an existing type (grep the table address). Do not reuse the type of a different table or object.
- The table class (`EcoSectorCells`, named after its content) holds `static constexpr uintptr_t kAddress` and the entry
  count, and returns `static Elem &At(uint32_t id)`. `At(id)` gives the same bytes as the original's
  `base + id * sizeof(Elem)`; drop a cast only when the index type has the same bits.
- The element struct (`EcoSector`) holds one dword or record, with accessors, named methods for the original's steps
  (`AddCell()`) and `static_assert(sizeof(...) == N)`.
- A scalar next to the table that the same functions use (a search cursor) belongs in the table class. A loop over the
  whole table becomes a static method (`Clear()`), written with the original's element width. Tables with a different
  address or element size stay separate classes.
- Keep index ranges the original does not check, and note the overrun in the header as a bug of the original.

Add no abstraction the original code does not need (no templates, no policy objects). A helper that is used once and does
not name a step is noise. Split a long function only where each step has a name the reader needs; keep the hook's
signature and `ret` size.

## Real classes
- A class of the game is a C++ class with `virtual` methods, inheritance, a real constructor and destructor. No exe
  vtable address, no vtable member, no `VFUNC` or raw vptr read on it. A family converts as a whole.
- A converted class that nothing derives from is `final`. Base classes are not, and a class that still gets its vtable
  from a raw store is not (the compiler would call its methods directly).
- The build has no RTTI: identify a type with a virtual method or a type id, not with `msvc6::RTDynamicCast`.
- No dynamic initialisers (they would run before the game's start-up): no namespace-scope or static object with a constructor. Use
  `alignas(8) static uint8_t s_storage[N];` (`alignas` on declaration and definition) and placement new.
- Saved classes keep their saved format (a load/save adapter where the layout changes).

## Globals: owned by their class
- The rebuild keeps no state in the exe's memory. A global is a variable of the rebuild, owned by its class: a `static`
  member, or an accessor `Instance()` over static storage (`Current()` for a stored pointer). No new fixed addresses.
- No dynamic initialisers (they run before the game's start-up): constant initialisers, or raw storage plus placement new.
- A global that is not a class (flag, counter, table) is declared with its owner. One with no owner gets a header of its own.
- For the map grids use `game::map::Landscape::Get()` (`CellFlags()`, `StepFlags()`, `TileIds()`, `CellWords()`,
  `TerritoryIndex()`, ...). Game functions and imports are named once: in the owner's header, `msvc6_crt.h`,
  `BBSupportImports.h`, `Win32Imports.h`, the `engine\` classes. No `IAT_PTR` casts
  elsewhere.

## Objects by id
- `CObjectList::Instance().Get<T>(id)` gives the object when the id holds one of `T`'s kind (`T::AcceptsKind`), else null.
  Do not write the lookup, null test, kind test and cast by hand. Use `CObjectList::Instance()[id]` only where the original
  tests no kind, or does something with an object of another kind.
- The ids in use: `for (const int id : CObjectList::Instance().OccupiedIds())`.
- The buildings of a player and kind are walked with `for (CBuilding &building : lists.BuildingsOf(player, kind))`; add
  `.UpToOtherKind()` where the walk ends at an id that holds no building. The body must not unlink the building.
- The moving entities of a list (the chain along `nextListId`): `for (MovingEntity &entity : MovingEntityChain(head))`.
  It tests no kind and the body must not unlink the entity.

## Use the known symbol
Before writing a raw address or offset, look for its name: a member of the type (the header and its `static_assert`s), a
constant or `GAME_VAR` name in the folder, a rebuilt member that already reaches the data, a DLL symbol (`disasm.py`
annotations, `kHooks` labels). Grep the address and offset before writing, and again before the commit. If there is no
name, add one.

## Constants: name the game values, keep the arithmetic
- Name a value that means something in the game or the control flow: a probability or threshold, a kind or object id, a
  flag, a mode or state number, a tick period, a special-case value, a game address, a vtable slot. Use an enum for a set
  of values.
- Keep arithmetic literal: shifts (`>> 4`), record and entry sizes (`* 42`), byte offsets into memory that has no type,
  masks used only for bit operations (`& 0xF`), small bias or loop terms (`- 2`, `% 6`, `< 5`). An offset into an object
  whose type is known is a member, not a literal (see "Members, not offsets").
- When two or more files of a folder or class family use the same value, move it to `<folder>\<Scope>Constants.hpp`
  (e.g. `game\roles\RoleConstants.hpp`). Look there before adding one. A value used by one file stays in it; per-class
  event types and states stay in that class's `.cpp`.

## Includes and `using`
- No `using namespace` in a header; headers spell names with their namespace. A `using` declaration is allowed only in a
  `.cpp`, at file scope or in a function.
- There is no catch-all header; do not add one. A `.cpp` includes the headers of what it uses, by path
  (`"game/CEcoSector.hpp"`), and does not rely on another header to bring one in.
- Include a global's owner header only where its accessor is called or the type is named. A file that only passes the
  pointer on needs a forward declaration.
- A per-folder header (`RoleTypes.hpp`) only when most files of the folder need most of it.

## References and pointers
- Use `T &` (`const T &` when only read) when it always names an object: never null, not reseated, not owned.
- Keep a pointer when null is valid or checked, when it is reseated (list walks), stored in a game structure or global,
  owns the object, is used for arrays or byte arithmetic, or is `void *`.
- Check the original first: a `test reg, reg` on the argument, or a caller that passes 0, means pointer.
- Hook thunks and function pointer types keep the binary's signature, with pointers; the thunk dereferences.

## Shared helpers, not copies
- Functions that run the same instructions with the same callees share one helper in their group's header. Compare every
  argument of every copy: one often differs. Blocks that differ in one step stay separate or take the difference as a
  parameter, written in the comment.
- The helper keeps the original's order of side effects, is named after what the game does, and takes its state as
  parameters. A header of helpers holds no types.
- Refactor the existing callers in the same commit; the hook count stays and checkrets stays at 0 mismatches. Do not
  share across groups only to save lines.

## Traps: these compile and then break the game

**Pointer or array.** An address holds the data or a pointer to it. Decide from the listing:

| Listing | The address holds | Write |
|---|---|---|
| `mov reg, [addr]`, then `[reg + idx*4]` | a pointer | `GAME_VAR(T *, addr)[i]` (better: a `Current()` accessor) |
| `[idx*4 + addr]` or `[reg + addr]` | the array itself | `reinterpret_cast<T *>(addr)[i]` |

The wrong one reads the globals behind the address and may still pass every test. Sweep the files you touched:
`rg -n "(reinterpret_cast<[^<>]*\*>\s*\(|\(\s*(const )?[\w:]+ ?\*\s*\))\s*(0x[0-9A-Fa-f]+[uU]?|[A-Z][A-Z0-9_]{5,}|k[A-Z]\w+)\s*\)*\s*\[" main/src`
and `rg -n "GAME_VAR\([^)]*\*\*, *0x[0-9A-Fa-f]+\)\[" main/src` (or the Grep tool). Check each hit against the listing.

**Signedness.** `jl` / `jg` is a signed compare, `jb` / `ja` unsigned. The C++ types must match.

**Return value in `eax`.** A hooked function returns whatever is in `eax`. If a caller reads it, return it, even when the
original looks `void`. Read the original's tail and the callers. Read a getter to its last `ret`: it can hide a side effect.

**Calling an original.** `((void (CC_THISCALL *)(void *, int32_t))0x00432AE0)(this, value);` Read the callee's first
instructions: `ecx` used before written means `CC_THISCALL`, pass the object. Nothing checks the cast except
`tools\checkcalls.py <exe>`; run it after adding one.

**Virtual calls.** On an object that is not converted yet, `VFUNC(obj, i)` takes a slot index, not the byte offset:
`call [eax+8]` is `VFUNC(obj, 2)`. A `void` slot body may leave a result in `eax` that a caller reads: return it.

**Out-buffers.** A local passed by address to a callee or import gets the size the original frame reserves for it
(`sub esp, N`), not only the fields the function reads.

**Unbounded string functions are banned.** `strcpy`, `strcat`, the `sprintf` and `wsprintfA` families and their wide,
`lstr` and `_mbs` forms do not compile (`common\util\BannedFunctions.hpp`, included by the build before every C++ file).
Use `util::CopyText`, `util::AppendText` and `util::FormatText` (`util/BoundedText.hpp`). They take the size from an array;
for a pointer, pass the size of the buffer it points into, and do not add a pointer overload without one. Text that does
not fit is cut. Hand-written copy loops and `memcpy` of a text are not caught: bound them too.

**Floating point.** Values that feed the simulation, seeds or saves use the original x87 instructions as inline asm (do
not call the original code). Display-only values may be plain C++, with a comment saying where they can differ. Either
way, keep the original listing as a comment above the function.

**Bugs of the original** are kept, marked `/* bug of the original kept: ... */`. Reporting them is in `s4-rebuild`.

**Converting a class to C++ virtuals.** Every raw slot call on its objects must go: the old callers pass the object
as a stdcall argument, and the compiler's thiscall slot reads it as the first parameter. Search for `VFUNC` and also
for byte-offset helpers (`VtableSlot<...>(part, 0x0C)`, offset / 4 = slot); a grep for `VFUNC` alone misses them.

**Declaration order is vtable order**, the virtual destructor included: a destructor declared first takes slot 0 and
shifts every other slot. Declare the virtuals in the original's slot order (a destructor in slot 2 is declared third),
then compare the built vtable with the original's, slot by slot.

## MSVC6 ABI (`common\msvc6.h`)
- Compiled with `zig clang --target=i686-pc-windows-msvc -fexceptions -fcxx-exceptions -fno-rtti`, linked with zig's
  MinGW tools; `runtime.cpp` supplies `new`/`delete` (the game's), `_purecall` and `__chkstk`. No standard headers
  (`<cstring>` is not found): use `__builtin_memset` / `__builtin_memcpy`.
- `CC_THISCALL` (this in ECX, callee pops), `CC_STDCALL`, `CC_CDECL`, `CC_FASTCALL` (GfxEngine map callbacks). Check
  every `ret N`.
- A rebuilt state is a C++ class derived from `CGameState`; `S4R_STATE_THUNKS` call its members qualified, so the
  original factory, constructor and vtable slots can all be redirected.
- Events: `CEvn_Event` (inline constructor as VC6 expands it) and `CEvn_Logic` (vtable import 0x5C10AC, 0x20 bytes); some
  places use the imported constructor `??0CEvn_Event@@QAE@IIIE@Z` instead (`CEvn_Logic::FromImport`).
- Large structs passed by value work as POD structs: clang copies them to the stack and the thiscall callee pops them.
- `std::string` = `MsvcString` {allocator byte, ptr, len, res}, 16 bytes; refcount byte at `ptr[-1]`. `std::wstring` =
  `MsvcWString` (same layout). Drive them through their members (`msvc6_string.h`; our own code, built from the listings of
  MSVCP60.DLL; nothing is imported from that library). Text is read and written with `io::stream::TextReader` /
  `TextWriter`.
- A function returning `std::string` takes a hidden out pointer: declare it explicitly as the first argument. A string by
  value: pass the struct; clang copies it to the stack as MSVC does; the callee destroys it.
- C++ exception frames: an unwind action is a `msvc6::UnwindGuard` (`Dismiss()` on success for a half-built object), a
  catch block is `try`/`catch`; a catch clause names a type of `main\src\thrown\` (the runtime matches the decorated name, so they stay global).
  Older code emulates `catch(...)` with an SEH frame (`winmain.cpp`, `S4R_CatchAllHandler` in `CConfigManager.cpp`):
  record {next, handler, jmpbuf}, `fs:0`, RtlUnwind, `__builtin_setjmp/longjmp`, and the handler registered with
  `__asm__(".safeseh _Name")`.
- Inlined C++ objects of a library (e.g. BaseLib file classes) that are still shared with a DLL keep their byte
  layout; the others become ordinary classes.

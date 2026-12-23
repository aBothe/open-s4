---
name: s4-symbol-names
description: Deduce meaningful names for unnamed symbols (fields, offsets, getters, tables, constants, helper functions) of the S4 rebuild from their callers and uses, and make rebuilt method code more expressive by replacing raw offsets and magic numbers with named members and small helpers. Use when asked to decode, name, rename or clarify a field, property, offset or guessed name (PlayerWordXXX, "+0x1234", "table at +0xNNN", FUN_xxxx), or to make rebuilt code more readable. Works on src\ in Exe\decomp\rebuild; the rebuild itself is the s4-rebuild skill.
---

# S4 symbol naming: decode names from evidence, make method code expressive

Repository: `Exe\decomp\rebuild\` (the game is `A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe`). Read `.claude\skills\s4-rebuild\SKILL.md` for the
shell rules (PowerShell for build, test and tools; Bash only for git), the namespace and class rules, and the build and
test steps. This skill does not repeat them; it says how to find and apply names.

## 1. Rules that always hold
- **Evidence first.** A name is given only when a caller, a string, a table, RTTI, a vtable slot or a Lua binding
  shows what the value is for. Otherwise keep the address-based name and mark it a guess in the comment
  ("The name is a guess: the field's meaning is not known.").
- **Name the use, not the number.** `PlayerKind1ByOwnerTotal` says what the value counts; `PlayerWordE3C` says where it
  sits. Prefer a name that a reader of the caller would recognise.
- **Record the evidence.** Each name's comment gives the original address, the offset, and the caller or string that
  showed the meaning (for example "CountEvent (0x4B9020) adds one here"). A `static_assert(offsetof(...) == 0xNN)`
  pins the offset.
- **Names are not behaviour.** A rename must not change any byte the game reads or writes. Check it with the build,
  `tools\checkrets.py`, and a seed trace (see section 6).
- **Lua and game-facing names stay.** Names of Lua commands (`SetFightingStrength`), hook names in `kHooks[]` that
  match the original's known strings, and BUGS.md rows keep their existing wording unless the rename is the point.
  Hook names change only together with the `kHooks[]` entry.
- **Never rename by guess across files.** If two candidate names fit, keep the neutral one and write both in the
  comment; ask the user only if the choice changes behaviour or public names.

## 2. Find the evidence
Use the repository tools with `& $env:PYTHON -I tools\<tool>` in PowerShell:
- `disasm.py <exe> <start> <end>`: the code around a use, with string and IAT annotations.
- `findptr.py <exe> <hex>...`: where a value or address is stored (tables, vtables, Lua registration lists).
- `findstr.py <exe> <text>...`: strings that name the thing (UI or log strings). The exe's spelling may differ from
  the UI ("Offence"/"Defence" in the exe, "Offensive"/"Defensive" on screen).
- `rtti.py <exe>`: class names and vtables; a vtable slot's callers show its role.
- For callers, scan `.text` for `E8`/`E9` rel32 to the target as well as Ghidra's `Xrefs.java`/`XrefsAll.java`
  (Ghidra misses calls through jumps). Ghidra's `Decomp.java` is only a guide: the listing is authoritative.

For each unnamed item write down, before editing:
1. **Readers and writers**: every function that reads or writes the offset (direct and through a getter).
2. **What the caller does with the value**: a comparison with a threshold, a division by a count, a value copied to a
   table, a text shown on screen. The use names the field.
3. **Its neighbours**: fields next to it that are already named (a total next to its per-kind table, a base next to
   the value it limits).
4. **Its origin**: the code that fills it (a per-tick update, a game event, a script command).

Accept a name when at least two of these agree. Note the disagreement otherwise.

## 3. Naming conventions in this repo
- Members of a class: `CamelCase`, starting with the meaning (`PlayerKind1ByOwnerTotal`, `SettlerEventsClass0`).
  Counts end in `Count` or `Total`; flags start with `is`/`has`; limits say `Min`/`Max` or `Base`.
- Getters that read a record return the field's name without `Get` (`PlayerFightingStrength`); a setter is
  `SetX`. Keep the thunk `S4R_<Class>_<Name>` in step with the member name.
- Table indices: name the table by what it indexes (`killsByAttacker`, `killsByOwner`), not by a number.
- Table types: a global table indexed by an id gets a class named after its content (`EcoSectorCells`), and its
  element a struct named after one entry (`EcoSector`); section 4, rule 8.
- Constants: a game value gets a named constant at the top of the file (`kMaxDisplayedStrength = 0x180`); plain
  arithmetic (shifts, `* 0x1128`, `+ 4`) stays literal (see the constants section of the s4-rebuild skill).
- One type per header; a new type gets its own header named after it.
- Namespaces and class placement as in the s4-rebuild skill. Do not add `using namespace` to a header.

## 4. Make method code expressive
A rebuilt method should read as the game's logic, with the layout and the magic numbers in one place.
Apply these steps to the functions you touch (do not sweep other files for them):
1. **Replace raw offsets** on typed pointers with named members, and add a `static_assert(offsetof ...)` in the
   header. Cast to `char *` only for the per-player block arithmetic and say so in the comment.
2. **Replace repeated record arithmetic** (`this + 0x112C + 0x1128 * (p - 1)`) with one helper (`Record(p)`) that
   returns the block, and use it everywhere in the class. Check the 1-based index (the code here uses `p - 1`).
3. **Name the magic numbers** that mean something in the game: thresholds, limits, flags, scale factors with a
   meaning (`100` for a percentage, `0x180` as a cap). Keep shifts and plain masks literal.
4. **Split long functions** at their logical steps only when each step has a name the reader needs ("the value
   scaled to the record", "the clamp to the minimum"). Keep the hook's signature and `ret` size unchanged.
5. **Use the field names in comments** instead of offsets; keep the original address in the first line of the comment.
6. **Keep the original's bugs** with a `/* bug of the original kept: ... */` comment; do not "fix" them while naming.
7. **Give the function a name that says its job** when the `S4R_` name is a guess (the member name, not the address).
8. **Extract table expressions into a table type.** An expression that indexes a global table by an id, such as
   `GAME_VAR(int32_t, kEcoSectorCells + static_cast<uintptr_t>(id) * 4)`, `GAME_VAR(uint32_t, kEcoSectorCells + 4u * id) = 0`
   or `GAME_VAR(int32_t, kEcoSectorCells + 4u * ecoSector) += 1`, is replaced by a table class and an element struct:
   - **Check first** whether a type for the table or its element exists: `git grep -n -i "<table address>"` and
     `git grep -n "class \w*\|struct \w*"` in the folder. Reuse it. Do not reuse a type for a different table: the game
     object at 0x7798A4 (`CEcoSector`) is not the cell-count table at 0x8F3E0C, so the struct is `EcoSector`, not `CEcoSector`.
   - **The table class** (`EcoSectorCells`) holds the table's address as `static constexpr uintptr_t kAddress` and the
     entry count, and returns the element through `static Elem &At(uint32_t id)`. The name is what the table holds,
     not its address. Put the address comment and the evidence in the header.
   - **The element struct** (`EcoSector`) holds one dword or record. Each property is an accessor (`CellCount()`,
     `SetCellCount(n)`) and a `static_assert(sizeof(...) == N)` pins the size. A step the original does
     (`+= 1` in CountSectors) becomes a named method (`AddCell()`). The struct keeps the private field with its offset
     comment, like `TileRecord`.
   - **Namespace and files**: the folder's namespace (`game::map`), one type per header (`EcoSector.hpp`,
     `EcoSectorCells.hpp`). The owner (`CTiling.cpp`) includes the new header; the owner's header keeps only the
     comment that points to the table class.
   - **The address arithmetic stays as the original computes it.** `At(id)` indexes an `Elem *` with `id`, which
     gives the same bytes as `base + id * sizeof(Elem)` in 32-bit pointer arithmetic. The casts are dropped only when
     the index type has the same bits.
   - **Neighbouring globals and bulk loops.** Look at the addresses around the table (`findptr.py`, the owner's
     constants): a scalar right in front of or behind it that the same functions use (the search cursor at 0x86BE00 in
     front of the cache at 0x86BE04) belongs in the table class (`Cursor()`, `SetCursor()`). A loop that fills or clears
     the whole table (RebuildSectors) becomes a static method of the table class (`MarkAllUnused()`, `Clear()`), written
     with the original's element width (0x2000 dwords for a 0x4000-word table) so the bytes stay the same.
     Two tables used by the same functions stay two classes: do not merge tables of different address or element size.
   - **Index ranges the original does not check** (a key up to 0xFFFF into a 0x4000-entry table) are kept as the
     original does them; write the overrun in the table header as a bug of the original kept (rule 6).
   - Verify it as a rename (section 6): the trace must be identical.

Do not add abstractions the original code does not need (no templates, no policy objects). A new class is allowed
only for the table and element types of rule 8, and only when the table is used by the class. A helper that is used
once and does not name a step is not expressive, it is noise.

## 5. Procedure for one symbol or one class
1. Read the header and the `.cpp` of the class (`main\src\game\...`), its thunks in the header and the `kHooks[]`
   lines in `main\src\dllmain.cpp` (`grep -n` the name).
2. Gather evidence (section 2) and write the candidate name and its reasons in a short note.
3. Rename: members, thunks, the callers inside `src\` (use `git grep -n <old>` to find them all), and any comment that
   quotes the old name. Keep old names out of `BUGS.md` rows unless the row is about that name.
4. Update the comments with the address, offset, and the evidence.
5. Add or update `static_assert(offsetof)` for every named field.
6. Build, check, test (section 6), commit, push (section 7).

## 6. Verify
- Setup: system Python lacks `pefile`, `capstone`, `ziglang`; create a venv in the scratchpad and install them first.
- Build: `$env:PYTHON = '<scratchpad>\venv\Scripts\python.exe'; cmd /c .\build.cmd` in the repository folder. Check for
  new errors (warnings from the existing macro redefinitions were already there).
- Stack cleanup: `& $env:PYTHON -I tools\checkrets.py "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe" build\S4Rebuild.dll` must say 0 mismatches.
- Behaviour: `powershell -NoProfile -ExecutionPolicy Bypass -File tools\test\seedrun.ps1 -Mission romans1 -Skip "<full hook names>"`
  and compare with the hooks on. Use the full `kHooks` names; short names skip nothing. Skip every hook whose body you
  touched. `grep -n` the function in `dllmain.cpp` first: a function with no `kHooks[]` entry (or one reached only
  through a vtable patch) cannot be skipped and the trace does not exercise it; say so in the commit and the report.
  Also run `tools\test\random-map.ps1` when the code runs during map generation (sector and tile tables). Renames only: the trace must be
  identical. If a change is more than a rename, also run the other seed suites the class touches.
- A name is correct when the caller's code still reads as the game's logic after the rename. If it reads worse, the
  name is wrong; keep the guess and say so.

## 7. Commit and push
- Work on `main` (no feature branch). Commit at a milestone: one class or one renamed group, built and checked.
- Commit message: the subject says what was named (`game: name the decoded CStatistic player getters`); the body gives
  the evidence in a few lines, the counts (checkrets, seed trace) and which names remain guesses. Write the message with
  a Bash heredoc (`git commit -F - <<'EOF'`), not PowerShell `Set-Content`, which adds a BOM.
- End with `Co-Authored-By: Claude Haiku 5.5 <noreply@anthropic.com>`.
- Push to `origin/main`; never force-push.

## 8. What to report
- The names given, each with its one-line evidence and the callers checked.
- Names left as guesses, and what would settle each one (a caller not yet found, a string, a Lua binding).
- Build, checkrets and seed-trace results, stated as they came out.

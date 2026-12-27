---
name: s4-symbol-names
description: Deduce meaningful names for unnamed symbols (fields, offsets, getters, tables, constants, helper functions) of the S4 rebuild from their callers and uses, and make rebuilt method code more expressive by replacing raw offsets and magic numbers with named members and small helpers. Use when asked to decode, name, rename or clarify a field, property, offset or guessed name (PlayerWordXXX, "+0x1234", "table at +0xNNN", FUN_xxxx), or to make rebuilt code more readable. Works on src\ in Exe\decomp\rebuild; the rebuild itself is the s4-rebuild skill.
---

# S4 symbol naming: decode names from evidence, make method code expressive

Repository: `Exe\decomp\rebuild\` (the game is `A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe`). Read `.claude\skills\s4-rebuild\SKILL.md` for the
shell rules (PowerShell for build, test and tools; Bash only for git) and the build and test steps. Before changing C++,
load the `s4-coding` skill (`.claude\skills\s4-coding\SKILL.md`): it has the namespace, class, member, constant and
table-type rules. This skill does not repeat them; it says how to find and apply names.

## 1. Rules that always hold
- **Evidence first.** A name is given only when a caller, a string, a table, RTTI, a vtable slot or a Lua binding
  shows what the value is for. Otherwise keep the address-based name and mark it a guess in the comment
  ("The name is a guess: the field's meaning is not known.").
- **Name the use, not the number.** `PlayerKind1ByOwnerTotal` says what the value counts; `PlayerWordE3C` says where it
  sits. Prefer a name that a reader of the caller would recognise.
- **Record the evidence in the commit message**, one line per name (for example "CountEvent (0x4B9020) adds one here").
  In the code the name speaks for itself ("Expressive names, few comments" in `s4-coding`): the origin address, a
  `static_assert(offsetof(...) == 0xNN)` for the offset, and a note only for a guess.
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
  element a struct named after one entry (`EcoSector`); "Tables indexed by an id" in `s4-coding`.
- Constants: a game value gets a named constant at the top of the file (`kMaxDisplayedStrength = 0x180`); plain
  arithmetic (shifts, `* 0x1128`, `+ 4`) stays literal ("Constants" in `s4-coding`).
- Files, namespaces and class placement as in `s4-coding`.

## 4. Make method code expressive
A rebuilt method reads as the game's logic, with the layout and the magic numbers in one place. Apply `s4-coding`
("Members, not offsets", "Tables indexed by an id", "Constants") to the functions you touch. In addition:
1. Delete comments that the new names make redundant; keep the original address.
2. Give the function a name that says its job when the `S4R_` name is a guess (the member name, not the address).
3. A table-type change is verified like a rename (section 6): the trace must be identical.

## 5. Procedure for one symbol or one class
1. Read the header and the `.cpp` of the class (`main\src\game\...`), its thunks in the header and the `kHooks[]`
   lines in `main\src\dllmain.cpp` (`grep -n` the name).
2. Gather evidence (section 2) and write the candidate name and its reasons in a short note.
3. Rename: members, thunks, the callers inside `src\` (use `git grep -n <old>` to find them all), and any comment that
   quotes the old name. Keep old names out of `BUGS.md` rows unless the row is about that name.
4. Trim the comments to what "Expressive names, few comments" in `s4-coding` allows.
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

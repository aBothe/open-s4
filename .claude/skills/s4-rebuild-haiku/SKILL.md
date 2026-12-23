---
name: s4-rebuild-haiku
description: Short step-by-step version of s4-rebuild for Claude Haiku. Rebuild one function (or a few) of S4_Main.exe in C++ into the S4Rebuild hook DLL, build, test and commit. Use only when running as Haiku; other models use s4-rebuild.
allowed-tools: Agent
---

# S4Rebuild, short version

You rewrite functions of `S4_Main.exe` in C++. A DLL replaces each original function with yours (a "hook").
Your C++ must do **exactly** what the original does, including its bugs.

The repository is `A:\gog-games\Settlers 4 Gold\Exe\decomp\rebuild`. The game is `A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe`.
The full rules are in `.claude\skills\s4-rebuild\SKILL.md`. Read a section there when this file does not cover your case.

## Always
1. Run build, test and Python commands with the **PowerShell** tool. Use Bash only for `git`.
   `build.cmd` run from Bash silently does nothing.
2. Read before you write: the disassembly, then the class header, then a nearby function that is already rebuilt.
   Copy the style of that function.
3. Never guess an address, an offset, a `ret` size or the 5 hook bytes. Read them with a tool.
4. Work on `main`. No branches. Never force-push.
5. Report what you really saw. If you did not run a test, say "not run".

## Agents
You may **always** use agents (the Agent tool). Do not ask first. Good uses:
- search many files for an address, offset or name;
- map what the callees of a function do;
- check your C++ against the disassembly a second time.

Give the agent the full paths, the addresses and the question. Tell it to report only and not to edit files or start the
game. Check its important claims (`ret` size, offsets, signedness) in the disassembly yourself before you use them.

## Setup (once per session)
`<scratch>` is your session's scratchpad folder.
```powershell
python -m venv <scratch>\venv
<scratch>\venv\Scripts\pip.exe install pefile capstone ziglang
```
In every new PowerShell call that builds or runs a tool:
```powershell
$env:PYTHON = '<scratch>\venv\Scripts\python.exe'
Set-Location 'A:\gog-games\Settlers 4 Gold\Exe\decomp\rebuild'
```

## Step 1: analyse
```powershell
& $env:PYTHON -I tools\disasm.py "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe" 0x42F540 0x42F5C0   # disassembly: start and end
& $env:PYTHON -I tools\rets.py "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe" 0x42F540           # ret sizes
& $env:PYTHON -I tools\rtti.py "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe" Temple             # class names and vtables
& $env:PYTHON -I tools\findptr.py "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe" 0x42F540        # where the address is stored (vtables, tables)
& $env:PYTHON -I tools\findstr.py "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe" "some text"     # strings
```
Find who calls it (direct `call` and `jmp`; `findptr.py` only finds stored pointers):
```powershell
& $env:PYTHON -I -c "import pefile,sys,struct; pe=pefile.PE(sys.argv[1],fast_load=True); t=int(sys.argv[2],16); x=pe.sections[0]; c=x.get_data(); b=pe.OPTIONAL_HEADER.ImageBase+x.VirtualAddress; print([hex(b+i) for i in range(len(c)-4) if c[i] in (0xE8,0xE9) and b+i+5+struct.unpack_from('<i',c,i+1)[0]==t])" "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe" 0x42F540
```
Already rebuilt, or already named? Search `main\src` for `0x0*42F540` with the **Grep** tool (`-i`). `rg` is not installed
for PowerShell.
Check each point before you write code:
- [ ] The start address is a real function start.
- [ ] I read to the **last** `ret`, not only the first lines.
- [ ] `ret N`: N / 4 = number of stack arguments (thiscall and stdcall). Plain `ret` with arguments = cdecl.
- [ ] `ecx` used before it is written = thiscall (a class member). If the function overwrites `ecx` first, ignore what
      the callers put there.
- [ ] The argument pushed **first** by the caller is the **last** parameter.
- [ ] Each callee's `ret N` checked (`rets.py`): it moves `esp`, so later `[esp+X]` offsets depend on it.
- [ ] The comment says only what the listing shows: no "when X is set" without a `test` or `cmp` on X.
- [ ] `jl` / `jg` = signed compare. `jb` / `ja` = unsigned. My C++ types match.

## Step 2: write the C++
- A function with `this` is a **member of its class**. Find the class with `rtti.py` and in `main\src`.
- A function without `this` that belongs to a class is a `static` member.
- A helper that no class owns (copy, fill, search in memory) is a free function in namespace `util`, in `main\src\util\`,
  next to the most similar one.
- One class per `.hpp` and `.cpp`, named after the class. Every class is inside a namespace named after its folder.
- No `using namespace` in headers. Include what you use. `build.cmd` finds new `.cpp` files by itself.
- Comment each function with its original address, the calling convention and the `ret` size.
- Rebuild the helpers it calls if they belong to the same subsystem. Otherwise call the original:
  `((void (CC_THISCALL *)(void *, int32_t))0x00432AE0)(this, value);`
  **First check the callee in the disassembly**: if it reads `ecx` before writing it, it is `CC_THISCALL` and you must pass
  the object. A call that leaves the object out compiles, passes checkrets and reads garbage. Check the existing casts to
  an address you rebuild, too (Grep the address).

**Calling a rebuilt function.** First leave rebuilt callers calling the original address, run the `-Skip` comparison of
step 4 (it only tests calls that go through the address), then replace those calls with direct C++ calls, build and test
again. An argument or callee whose meaning you do not know keeps a plain name (`a`, `b`, the address) and a comment.

A hook needs four things. Real example:
```cpp
// header, inside the class
void Slot5(game::simulation::ObjectBase *obj, uintptr_t *out);
// header, after the namespace
void CC_THISCALL S4R_CDarkTempleRole_Slot5(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *obj, uintptr_t *out); /* 0x42F540 */
// .cpp, the thunk
CC_THISCALL void S4R_CDarkTempleRole_Slot5(game::roles::buildings::CDarkTempleRole *self, game::simulation::ObjectBase *obj, uintptr_t *out)
{
    self->Slot5(obj, out);
    S4R_NO_TAIL_JUMP();
}
// main\src\dllmain.cpp, in kHooks[] (the header must be included there)
{0x0042F540, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_CDarkTempleRole_Slot5, "CDarkTempleRole::Slot5 (vtable slot 5; 0x42F540)"},
```
The label has no commas. Get the 5 bytes like this (never type them from memory):
```powershell
& $env:PYTHON -I -c "import pefile,sys; pe=pefile.PE(sys.argv[1],fast_load=True); print(', '.join('0x%02X'%b for b in pe.get_data(int(sys.argv[2],16)-pe.OPTIONAL_HEADER.ImageBase,5)))" "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe" 0x42F540
```

### Traps that have broken the game
**Pointer or array?** Look at the listing.
| Listing | The address holds | Write |
|---|---|---|
| `mov reg,[addr]` then `[reg+idx*4]` | a pointer | `GAME_VAR(T *, addr)[i]` |
| `[idx*4+addr]` | the array itself | `reinterpret_cast<T *>(addr)[i]` |

Both compile. The wrong one reads garbage, and the tests may still pass.

**Typed pointer + number scales.** `typedPtr + 0x1E` moves `0x1E * sizeof(*typedPtr)` bytes. For a byte offset write
`reinterpret_cast<uint8_t *>(typedPtr) + 0x1E`.

**Names, not numbers.** Use `obj->type`, not `*(uint16_t *)(p + 0x0C)`. Read the class header first. A global object is
reached with `Class::Instance()` or `Class::Current()`. A new named field needs
`static_assert(offsetof(Class, field) == 0xNN, "field");`.

**The return value matters.** If a caller reads `eax` after the call, your function must return it, not `void`.

**Shared code.** Before merging similar functions into one helper, compare every argument of every copy. One copy
often differs (a field at another offset, an extra check).

### Stop and report instead of guessing
- An offset disagrees with the class header.
- The function has C++ exception handling, floating point (x87) code or a jump table you cannot follow.
- You cannot tell what an argument or the return value is.
Write what you found in your reply and go to the next function.

## Step 3: build and check
```powershell
cmd /c .\build.cmd *> <scratch>\build.log; "build exit $LASTEXITCODE"
Select-String -Path <scratch>\build.log -Pattern 'error:'
& $env:PYTHON -I tools\checkrets.py "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe" build\S4Rebuild.dll
& $env:PYTHON -I tools\checkcalls.py "A:\gog-games\Settlers 4 Gold\Exe\S4_Main.exe"     # casts to original addresses; 4 known hits, no new ones
```
- [ ] No `error:` lines. Warnings about redefined macros are old.
- [ ] No standard headers (`<cstring>` is not found): use `__builtin_memset` / `__builtin_memcpy`.
- [ ] checkrets says **0 mismatches**. A mismatch means your calling convention or argument count is wrong.
"undeclared identifier" or "reference is ambiguous" usually means a namespace or include is missing.

## Step 4: test
First: `Get-Process S4_Main -ErrorAction SilentlyContinue`. If it runs, the user is playing: **do not test**.
If your task names which tests to run, run only those.

After a batch of 3 new functions (or before a commit), run in this order, one at a time:
```powershell
$env:S4REBUILD_COUNT = '1'
powershell -NoProfile -ExecutionPolicy Bypass -File tools\test\savetest.ps1 -Name n
powershell -NoProfile -ExecutionPolicy Bypass -File tools\test\loadtest.ps1 -Save n -Name m
powershell -NoProfile -ExecutionPolicy Bypass -File tools\test\seedrun.ps1 -Mission romans1
powershell -NoProfile -ExecutionPolicy Bypass -File tools\test\seedrun.ps1 -Mission dark-test
powershell -NoProfile -ExecutionPolicy Bypass -File tools\test\random-map.ps1
```
**An exit code of 0 does not mean it worked.** After the load test do both, before the next script:
```powershell
Select-String -Path build\test\m.log -Pattern 'exception 0xC0000005'   # must find nothing
```
and open `build\test\m-game.png` with the Read tool. It must show the game, not an
error dialog, a black screen or a missing building. After each other script, search `A:\gog-games\Settlers 4 Gold\Exe\S4Rebuild.log` for
`C0000005` too. `exception 0xE06D7363` is normal.

To check that your hooks do not change the simulation (use the **full** hook label; a short name matches nothing):
```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\test\seedrun.ps1 -Mission romans1 -Skip "CDarkTempleRole::Slot5 (vtable slot 5; 0x42F540)"
```
This one command does **two** runs (hooks on, then skipped). Their logs are kept as
`build\test\seed-<mission>-fast-all.log` and `-fast-skip.log`; `S4Rebuild.log` only holds the last one, so look for hit
lines in the `-all` log.

Expected: `IDENTICAL`. Also check the log says how many hooks were left out, and that the number is not 0.
"10 / 11 trace lines" means one run printed one line more; only the lines both printed are compared.

**Did your function run at all?** With `S4REBUILD_COUNT=1` the log gets a line `hits <n> <label>` for each hook that
was called:
```powershell
Select-String -Path "A:\gog-games\Settlers 4 Gold\Exe\S4Rebuild.log" -Pattern 'hits .*<your label or name>'
```
No line means it was never called: `IDENTICAL` and "no crash" then say **nothing** about your code. Try another mission or
script; if none calls it, write "not exercised by any test" in the commit and the reply.

Never touch `Exe\ddraw.dll` or game files. The test scripts back up and restore `Config\*.cfg`; do not edit it yourself.

If a test fails: skip half of your new hooks and run again, until you find the bad one. Then compare it with the
disassembly line by line.

## Step 5: document, commit, push
- Document the function in the header comment of its source file. A bug of the original: keep it, comment it
  `/* bug of the original kept: ... */` and add a row to `BUGS.md`.
- Commit only when built, checked, tested and documented. Add your own files by name, not `git add -A`:
  the working tree may hold the user's uncommitted changes. Never commit anything from `Save\`.
```bash
git add <your files>
git commit -F - <<'EOF'
game: <what was rebuilt>

<addresses; checkrets result; which tests ran and what they showed; what is unverified>

Co-Authored-By: Claude Haiku 5.5 <noreply@anthropic.com>
EOF
git push origin main
```

## Reply to the user
Short and plain: what you rebuilt, test results as they came out, bugs found in the original, what you did not do.

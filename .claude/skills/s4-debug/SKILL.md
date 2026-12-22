---
name: s4-debug
description: Run the S4Rebuild game under the cdb debugger and wait for exceptions, so a crash can be reproduced by hand and the first-chance access violation, the registers and the stack are logged. Use when asked to start the game under cdb, to catch or reproduce a crash or 0xC0000005, to attach a debugger, or to find where an exception comes from.
---

# S4Rebuild: debugging a crash under cdb

Project: the repository `Exe\decomp\rebuild\` in the game folder. Read the `s4-rebuild` skill first for the build
setup (`$env:PYTHON` for `build.cmd`). Everything here runs in PowerShell, never Bash.

## What the script does
`tools\test\debug-watch.ps1` does the whole session:
1. optional `-Build`: runs `build.cmd` in the repository;
2. starts the game with `run.ps1 -KeepRunning` (the current `build\S4Rebuild.dll`, the config is backed up);
3. attaches cdb to the S4_Main process with a command file (`build\test\debug-watch.cmd`) that sets:
   - `FIRST-CHANCE AV` on every access violation, with the registers and 14 frames; cdb continues afterwards, so the game still crashes as it would without cdb;
   - `FIRST-CHANCE CPP-EXCEPTION` on each C++ throw (one line; these are normal, the game throws them);
   - a breakpoint on `0x515490` (the AI event handler, `CAIMain::Event`'s target) that logs `BADB-AI-EVENT-HANDLER` with the registers and 10 frames when its argument is above 0xFFFF.
4. prints the game pid, the cdb pid and the two output paths and leaves both running.

cdb output goes to `build\test\debug-watch.out`; the game's own log is `Exe\S4Rebuild.log` (the `CRASH exception` lines).

## Steps
1. Make sure the game is not running (`Get-Process S4_Main`). The script refuses to start otherwise.
2. Start: `.\tools\test\debug-watch.ps1` (add `-Build` after code changes, `-LoadSave <path>` to start from a save instead of the main menu).
3. Tell the user to reproduce the crash by hand. Do not play the game yourself unless asked.
4. After the crash: read `build\test\debug-watch.out` (the `FIRST-CHANCE` and `BADB` blocks) and the `CRASH` lines of `Exe\S4Rebuild.log`. Find the faulting module and RVA, disassemble it (`python -I tools\disasm.py`, see the `s4-rebuild` skill), and name the caller from the stack.
5. Done: `.\tools\test\debug-watch.ps1 -Stop` stops cdb, closes the game and restores `Config\*.cfg`. Always run it when the session ends; the config stays in the test state until then.

## Notes
- Earlier attempts failed silently: a `-logo` path with spaces and the `-QY` flag made cdb exit at once. The script uses the command file with quoted paths and no `-QY`, and captures stdout to a file, so a failed attach shows up in `debug-watch.out`.
- The `0x515490` breakpoint is set on the exe address; if the exe changes, update the address in the script and in this file.
- cdb is 32-bit (`Windows Kits\10\Debuggers\x86\cdb.exe`); the game is 32-bit too.

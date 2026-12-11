# Remaining AI economy classes (game::ai): status of this run

Group: CAIAgentGardeners, CAIAgentGeologists, CAIAgentMovingHome, CAIAgentPioneers, CAIAgentRecruitment, CAIConfigInt,
CAIConfigIntEx, CAIDarkTribe, CAIEventQueue, CAIGoalCache, CAIScripting, CAIWatchTowers, CAIShaman, CAIEcoSectorAIEx.

Only CAIAgentGardeners is rebuilt. The other classes are left out (see (d)). The in-game tests are still to be done:
the game was not run in this run (other agents share the game folder and Config\).

## (a) README rows

| class | vtable | functions and addresses | status | what was checked |
|---|---|---|---|---|
| CAIAgentGardeners (`game/ai/CAIAgentGardeners.cpp`, `.hpp`) | 0x5F73B4 | deleting destructor 0x512C00 (slot 0, ret 4), body 0x512C20 (jump to the base body 0x5030F0), tick 0x505800 (slot 1, ret 8: stub returning 0). The constructor is inline in the owner's constructor 0x512650 (original; the vtable store is at 0x512861, after the call of the agent base 0x5030A0 with "gardeners"). Load and Save are the base's (slots 3, 4: 0x503110, 0x503160, already rebuilt in CAIAgent.cpp). | rebuilt (the same shape as CAIAgentThieves) | the vtable dump (slots 0 to 4), the 5 hook bytes from pefile, the disassembly of the three functions; the tick stub is `xor eax,eax; ret 8`. Build: build.cmd succeeded and built `build\S4Rebuild.dll`; checkrets: 1967 hooks checked, 0 mismatches. The "installed" count is printed by the DLL at game start, which was not run here, so it is not confirmed. Not run in the game. |

## (b) BUGS rows

| number | function and address | finding | kept / fixed / not rebuilt |
|---|---|---|---|
| (blank) | CAIAgentGardeners::Tick 0x505800 (slot 1) | The tick is a stub: `xor eax, eax; ret 8`, the same as CAIAgentThieves::Tick (BUGS 109). The gardeners agent does nothing in its tick and returns 0. Verified against the disassembly: slot 1 of the vtable 0x5F73B4 is 0x505800. | kept (verified) |

No other bug was found in the rebuilt part.

## (c) Hook names added

- `CAIAgentGardeners deleting destructor` (0x512C00)
- `CAIAgentGardeners destructor body` (0x512C20)
- `CAIAgentGardeners::Tick (slot 1)` (0x505800)

They are in one block at the end of `kHooks` in `main/src/dllmain.cpp`, with the comment header "remaining AI agents, group
remaining-ai-economy (CAIAgentGardeners)".

## (d) Still original, and why

- CAIAgentGeologists (vtable 0x5F73CC): the tick (slot 1, 0x505810) is a large function (the economy logic with many helper
  calls, e.g. 0x5082C0, 0x508940, 0x5055D0, 0x5080F0, 0x514870, 0x514910). Not finished in this run; left out.
- CAIAgentMovingHome (vtable 0x5F739C): the tick (slot 1, 0x506580) is a real function (it reads the owner's fields and the
  sector tables). Left out.
- CAIAgentPioneers (vtable 0x5F5D70): the tick (slot 1, 0x5061A0) is a real function. Left out.
- CAIAgentRecruitment (vtable 0x5F5D88): the tick (slot 1, 0x5066F0) is a real function. Left out.
- CAIConfigInt (vtable 0x5C5A14) and CAIConfigIntEx (vtable 0x5F6F4C): the constructor 0x431180 and the value accessors
  need their layout confirmed first (the base vtable 0x5C5A40 and the string member are not yet understood). Left out.
- CAIDarkTribe (vtable 0x5F5790): a large owner object (its constructor 0x4FEED0 and the ticks are big). Left out.
- CAIEventQueue (vtable 0x5F6470), CAIGoalCache (vtable 0x5F73FC, a 0x32AC-byte object with a 0x50-entry table; its
  constructor 0x50B7B0 is found, the save and load are not), CAIScripting (vtable 0x5F6F78), CAIWatchTowers (vtable 0x5F7A48),
  CAIShaman (vtable 0x5F74DC) and CAIEcoSectorAIEx (vtable 0x5F6108): not started in this run; left out.

The vtable slots that are the base's (0x501B50, 0x503110, 0x503160) are the CAIAgent functions already rebuilt in
`CAIAgent.cpp`, so they are not hooked again.

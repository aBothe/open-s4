# Role vtable methods with the same code shape

Report only (no code change). Scan: `scratchpad\methods_scan2.py` (not in the repo): for each role class in
`game/roles/RoleCatalog.hpp` (28 vtables), each vtable slot is disassembled (capstone) up to its `ret`; the
instructions are compared after masking every immediate or address of 0x400000 and above. A group is listed
when two or more different function addresses have the same instructions and at least three instructions.

Masking hides the difference between calls to other functions and reads of other globals. A group is a
candidate only: read both bodies before merging. Slots that map to the same address in several classes are
inherited, not duplicated, and are left out.

| Slot | Meaning (from the interfaces) | Classes (distinct addresses) | Insns | Note |
|---|---|---|---|---|
| 1 | dump / save | pile: AnyWhere, BuildingSite, Deliver, Production, Storage, Trade (0x4194A0 ... 0x41C3A0); EyeCatcher | 18 | pile saves share the IPileRole layout: check the word at +0x04 and the writes |
| 1 | dump | FarmBuilding, GatherBuilding; Residence, Simple | 35, 36 | the two pairs may be the same dump with different class prints |
| 2 | scalar deleting destructor | 22 building classes | 11 | candidate for one helper that does the body and the free; each class stores its own vtable first |
| 5 | unknown | BigTemple, DarkTemple, Residence; FarmBuilding, GatherBuilding | 23, 40 | |
| 7 | type setter (SetEntry / SetType) | 12 building classes | 19 | the masked globals may differ (type tables) |
| 13 | unknown | AnimalRanch, Barrack; WorkUp | 32 | |
| 14 | unknown (IBuildingRole's slot 16 forwards to it) | FarmBuilding, GatherBuilding, SmallTemple | 3 | small: read it first |
| 16 | unknown | BuildingSite, Deliver | 11 | |
| 18 | slot 18 of the building forwarding | FarmBuilding, SmallTemple | 8 | |
| 19 | scalar deleting destructor of the pile roles | AnyWhere, BuildingSite, Deliver, Production, Storage, Trade | 11 | candidate for IPileRole (the four normal pile classes share IPileRole's base step already) |

Next step if these are to be merged: read each pair with `tools\dis.py`, confirm which calls and globals differ,
then move the common part into the base interface (IBuildingRole or IPileRole) and keep the class-specific calls
in the class.


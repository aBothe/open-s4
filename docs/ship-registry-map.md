# Ship registry: the functions behind the ship search (mapped, not yet rebuilt)

Scope: the ship search 0x525490 and the registry it reads. Read so far (disassembly); names are by use.

| Address | Role (by use) | Calls / reads |
|---|---|---|
| 0x525490 | ship search: registry update (0x526D90), CAStar64 search on 0x8079D8, registry clear (0x526CF0) | 0x526D90, 0x5194B0, 0x526CF0 |
| 0x526D90 | record the cell (0x526660 check, 0x526BB0 update) | 0x526660, 0x526BB0 |
| 0x526CF0 | cell test: ship word has bits 0xCB00 == 0xC000, then 0x526580 (register) and 0x526AE0 (mark bit 3 and the neighbours) | 0x526580, 0x526AE0 |
| 0x526580 | register a cell in a bucket of 4 (0x5265A0 finds the slot) | 0x5265A0 |
| 0x5265A0 | bucket of a cell: ((x>>4)&0xFFF) + ((y)<<6), times 16, base 0x9F90B4; returns the free slot | - |
| 0x526660 | is the cell in its bucket (4 entries) | - |
| 0x526AE0 | mark the cell's ship word bit 3 and the 4 entries of table 0x9F94B4 around it (distance <= 18), appends to list 0xA094C0 counters | 0x5264B0 |
| 0x526BB0 | recompute the coast of a cell: bit 11 cleared, 0x526260 on table 0x9F8CB4 and 0x9F94B4 buckets, then the word update | 0x526260, 0x5261B0 |
| 0x526260 | among 4 bucket entries, call 0x5264B0 for those within distance 18 (two tables: 0x9F90B4 and 0x9F8CB4/0x9F94B4) | 0x51BCA0 (HexDistance), 0x5264B0 |
| 0x5261B0 | minimum distances to the 4 entries (min values 10), returns (10-a)<<4 | 0x51BCA0 |
| 0x5264B0 | append an entry to a list (count at +0, items at +4) | - |
| 0x5264D0 | collect entries within distance 18 into a list | 0x51BCA0 |
| 0x526550 | clear table 0x9F8CB4 (0x4200 dwords) and set 0xA094B8 = 1 | - |
| 0x526570 | 0xA094B8 = 0 | - |
| 0x526790 | map-wide init: per-cell byte array (new, 0x81 fill) and a spiral of offsets | 0x5B0242 (new) |
| 0x526AA0 | set the ship word base 0xA094C8 and call 0x526790 (init), flag 0xA094C4 = 1 | 0x526AD0, 0x526790 |
| 0x526AD0 | clear 0xA094C4 and 0xA094C8 | - |
| 0x526CD0 | if 0xA094C0 is set: 0x526570, 0x526AD0, clear 0xA094C0 | 0x526570, 0x526AD0 |
| 0x526C80 / 0x526C90 | inc / dec the counter 0xA094BC | - |

Data: 0xA094C8 = the ship word base (per cell, 16 bits); 0x9F90B4 = bucket table A (16 bytes per bucket, count at +0);
0x9F8CB4 = table B (cleared by 0x526550); 0x9F94B4 = table C; 0x9F8CC0 and 0x9F94C0 = fields of the buckets (offsets +0xC of B and
a second table, not yet traced); 0xA094B8, 0xA094C0, 0xA094C4 and 0xA094BC = flags and counters of the registry.

Open: 0x526790 (the rest of the spiral loop), the tail of 0x526260 (table C loop at 0x526330), the exact meaning of the 4
entries of each bucket (cell ids, packed), and the meaning of the second counter table at 0x9F94C0.

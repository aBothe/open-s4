/* game/roles/RoleCatalog.hpp - catalogue of the settler and building roles of S4_Main.exe V2.50.1516 (documentation only;
   nothing includes this file). Sources: the RTTI list (tools\rtti.py), the vtables (tools\rets.py tbl:), the role-name
   table of the game (role ids, found at 0x493E00-0x494A00) and the rebuilt code under game\roles\.

   The ids that the rebuilt code uses by name are the enum SettlerRoleId in SettlerRoleId.hpp (the ids below are its values).

   Columns: role name (the game's name, the id from the role table, or "-"), RTTI class, vtable, status.
   Status: REBUILT = in this tree; PARTIAL = analysed, not rebuilt; ID ONLY = id known, class unknown; OPEN = not looked at.

   Settler roles (ISettlerRole interface, vtable 0x5C67A8):
     CARRIER        id 1    CCarrierRole          0x5C6904   PARTIAL: rebuilt: queue step (slot 9), logic step (slot 10, states
                                                              10 to 39, incl. the pile search of state 39), release (slot 16).
                                                              Original: handler (slot 14; cases 24, 25, 27 not read), constructor,
                                                              destructor, dump, slots 3, 5, 6, 7, 8, 11, 18, 20, 21, 28, 29.
                                                              Verified: hunt map trace identical; states 6, 16, 17, 18, 19, 21, 22 ran
     HOUSE_WORKER   id 4    CHouseWorkerRole      0x5C7890   REBUILT (all vtable functions except slot 1, the Save
                                                              through the stream library, which stays original). Shared role
                                                              of the stone cutter, woodworker, sawmill worker and others, per
                                                              the game; the planter is a candidate for it, unconfirmed.
                                                              Verified on the hunt map: 363 of 363 trace lines identical; logic
                                                              states 0, 1, 3, 4, 5, 0xA, 0x11, 0x18 ran; state 2 did not
     FREE_WORKER    id 5    CFreeWorkerRole       0x5C715C   OPEN (transports piles, many goals in tests)
     PLANTER        id 6    (unknown)             -          ID ONLY: the forester hut's worker (CPlanterRole, to be rebuilt)
     HUNTER         id 8    CHunterRole           0x5C79F8   REBUILT (HandleEvent, Release, base steps)
     PRIEST         id 9    CPriestRole           0x5C7E0C   OPEN
     PIONEER        id 0xB  CPioneerRole          0x5C7CB0   REBUILT (HandleEvent, LogicUpdate)
     GEOLOGIST      id 0xC  CGeologistRole        0x5C7424   OPEN
     GARDENER       id 0xD  CGardenerRole         0x5C72C8   PARTIAL (logic 0x44BCD0, handler 0x44C040; not the planter)
     DARK_GARDENER  id 0xE  CDarkGardenerRole     0x5C6A60   OPEN
     MUSHROOMFARMER id 0xF  CMushroomFarmerRole   0x5C7B54   OPEN
     SHAMAN         id 0x10 CShamanRole           0x5C9390   OPEN
     SLAVE          id 0x11 CSlaveRole            0x5C9504   OPEN
     FLEE           id 0x12 CFleeRole             0x5C7000   OPEN
     THIEF          id 0x13 CThiefRole            0x5C98C0   OPEN
     DONKEY         id 0x14 CDonkeyRole           0x5C6D18   OPEN
     DOOR           id 0x15 CDoorRole             0x5C6EA4   OPEN
     TOWER_SOLDIER  id 0x16 (CSoldierRole?)       -          OPEN
     SQUAD_LEADER   id 0x17 CSquadLeaderRole      0x5C7718   OPEN (second vtable 0x5C7730)
     SOLDIER        -       CSoldierRole          0x5C9664   OPEN (second vtable 0x5C967C)
     SABOTEUR       -       CSaboteurRole         0x5C7F68   OPEN (second vtable 0x5C7F80)
     BUILDER        -       CBuilderRole          0x5C6720   OPEN
     DIGGER         -       CDiggerRole           0x5C6BBC   OPEN
     HOUSE_WORKER / FREE_WORKER / CARRIER: see above.

   Other settler-side classes (not roles): CSettler 0x5C8238 (the settler object, slot 28 = goal setter 0x453FB0, OPEN).

   Building roles (IBuildingRole interface, vtable 0x5C4244). The building kind -> role type is a run-time table at
   0x68D18D (see 0x424AF0, the building factory); the forester hut's role type is not known yet:
     CSimpleBuildingRole     0x5C4EB4   OPEN
     CWorkUpBuildingRole     0x5C4E30   OPEN
     CProductionBuildingRole 0x5C4DAC   OPEN (woodworker / sawmill / stonecutter candidates, unconfirmed)
     CGatherBuildingRole     0x5C4D28   OPEN (woodcutter / stonecutter candidate, unconfirmed)
     CFarmBuildingRole       0x5C4CA4   OPEN
     CLookoutTowerRole       0x5C4C20   OPEN
     CMilitaryBuildingRole   0x5C4B9C   OPEN
     CResidenceBuildingRole  0x5C4B18   OPEN
     CCastleRole             0x5C4A94   OPEN
     CSmallTempleRole        0x5C4A10   OPEN
     CBigTempleRole          0x5C44F4   OPEN
     CDarkTempleRole         0x5C540C   OPEN
     CDarkMushroomFarmRole   0x5C4908   OPEN
     CEyeCatcherRole         0x5C498C   OPEN
     CBarrackRole            0x5C439C   OPEN
     CAnimalRanchRole        0x5C41C0   OPEN
     CBuildingSiteRole       0x5C50E0   OPEN
     CStorageBuildingRole    0x5C6244   OPEN
     CTradingBuildingRole    0x5C639C   OPEN
     CWorkshopBuildingRole   0x5C64F4   OPEN
     CManakopterHallRole     0x5C5A6C   OPEN
     CMineRole               0x5C5C98   OPEN
     CHJBRole                0x5C7674 / 0x5C768C   OPEN (the HJB helper: two vtables)

   Pile roles (IPileRole interface, vtable 0x5C3708): CAnyWherePileRole 0x5C36B4, CBuildingSitePileRole 0x5C3830,
   CDeliverPileRole 0x5C3958, CProductionPileRole 0x5C3C20, CStoragePileRole 0x5C3BCC, CTradePileRole 0x5C4098: all OPEN.

   Interfaces: ISettlerRole 0x5C67A8, ISelectableSettlerRole 0x5C80DC, IBuildingRole 0x5C4244, IPileRole 0x5C3708.

   Open questions: the planter's class (PLANTER, id 6); the woodworker, sawmill-worker and stonecutter roles and their
   buildings (no RTTI name matches them; the building roles above are the candidates).
*/

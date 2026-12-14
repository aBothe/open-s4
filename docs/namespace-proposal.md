# Namespace structure: proposal

Status: implemented on main (2026-12-10): game::ecosector a97c4b7, game::simulation f2ccec2, states subgroups
f57a780 / 38c8c8a / df4181f / a005af2, bare sub-namespace names aebde6a. Defaults used for the open questions:
game::simulation, game::states::game, add-on menus in game::states::addons. Deviations: CStateLoadGame and
CStateLoadType stay in game/savegame/ but are in game::states::menus; CStateAOCampaigns, CStateMDCampaigns and
CStateMDBriefing stay in game/states/campaigns/ but are in game::states::addons; `::game::` and `::addons::` are
written inside game::states to avoid shadowing. No lobby or MD2/XMD3 classes exist yet in the source, so no
game::states::lobby group. It does not depend on how the classes are split into files today; it says where each
kind of code should live, so that a namespace names what the code does. The rules it builds on are in
`.claude/skills/s4-rebuild/SKILL.md` ("Namespaces"): one namespace per folder, dependencies point down the layers
only, a `.cpp` includes what it uses, no `using namespace` in headers.

## What the tree has now

Counts of namespace blocks in `main/src` (2026-12-10):

| namespace | blocks | problem |
|---|---:|---|
| `game` | 117 | catch-all: the eco sectors, the simulation, the state machine and the UI share it |
| `game::states` | 20 | menus, campaigns, the game screen and the lobby are in one level |
| `io` | 27 | the sub-namespaces `archive` and `stream` exist, but some files name them without `io::` |
| `archive`, `stream`, `savegame` | 2, 4, 3 | nested names used without their parent (`archive` for `io::archive`, `savegame` for `game::savegame`) |
| `roles`, `movement`, `animals` | 13, 12, 32 | fine as `game::roles` etc., but written unqualified inside `game` |
| `hooks` | 1 | the DLL's hook table; a top-level name for a separate concern |

Some `.cpp` files have no namespace line; they define members of a class declared in a namespaced header, which is
correct as long as the definition is qualified (`void game::CLogic::Update()`).

## Proposed tree

Layers (lower layers never include higher ones): `msvc6` -> `util`, `io`, `config` -> `engine`, `resources` ->
`addons` -> `game::ecosector` / `game::simulation` -> `game::script`, `game::net`, `game::savegame` -> `game::states`.

```
msvc6                       ABI basics (MSVCRT, MSVCP60, EH records)       folder msvc6.h
util                        helper classes without a game counterpart       folder util/
io                          files, archives, streams, codec, chunks        folder io/
  io::file                  CFile, CFileEx, CFileSystem, FileLookup
  io::archive               CLibraryArchive
  io::stream                CMemStream, COStrStream
  io::codec                 Cipher, PackedDecoder/Encoder/Sort
  io::chunk                 CMapFile, ChunkRecord
config                      configuration manager and variables            folder config/
engine                      interfaces of the engine DLLs                  folder engine/
resources                   managers: text, sound, graphics                folder resources/
addons                      Add-On, Mission CD, CRegistry                  folder addons/
hooks                       the DLL's hook table (dllmain)                 dllmain.cpp only
game
  ecosector                 CEcoSector, managers, priorities, iterators    folder game/ecosector/
  simulation                the tick and the world: CGameRun, CLogic, CStatistic,
                            CBuildingLists, ObjectIds, MapCells, MapHeader, MapObject, object base classes
  animals                   game/animals/
  ai                        game/ai/ (the AI manager CAIMain; the AI agents and tasks follow in their own files)
  roles                     game/roles/
  movement                  game/movement/
  savegame                  game/savegame/ (writing and loading a save)
  script                    game/script/ (Lua registry, command library)
  net                       game/net/ (the session, clients, Winsock)
  states                    game/states/ (the state machine: CGameStateHandler, StateList, CGameState)
    states::menus           main menu, load game and its type, tutorial, credits, message box, video,
                            slideshow, victory screen, end statistic, eco statistic
    states::campaigns       the single player menus and the Three Races, Dark Tribe campaign screens,
                            their briefing (CStateLocalType, CStateCampaign3X3, CStateCampaignDark, CStateBriefing)
    states::addons          the Add-On, Mission CD, Mission CD 2 and Mission CD 3 menus and briefings
                            (CStateAO*, CStateMD*, CStateMD2*, CStateXMD3*)
    states::lobby           the multiplayer lobby (CStateLobby*)
    states::game            the game screen: CStateGame, its input, run, render, view and options
```

What moves, and what does not:

- `game::ecosector` is the target named in SKILL.md. Its classes are still in `game`; this moves them.
- `game::simulation` gathers the top-level `game/*.cpp` files that are neither eco sector nor screen code
  (`CGameRun`, `CLogic`, `CStatistic`, `CBuildingLists`, `ObjectIds`, `MapCells`, `MapHeader`, `MapObject`, the
  object base classes, `MovingEntity`, `Building`, `CDecoObject`). Until the move, they stay in `game`.
- `states::menus`, `states::campaigns`, `states::addons`, `states::lobby`, `states::game` are the folders under
  `game/states/` with their campaign and add-on subfolders (`game/states/campaigns/` exists). The move is one
  commit per group, and the names of the classes stay the same.
- `archive`, `stream`, `savegame` used without their parent get their full names (`io::archive`, `io::stream`,
  `game::savegame`) in every file. This is a mechanical change.
- `hooks` stays as it is (it is not a game concept).

## Rules that go with it

1. Every class and struct sits in the namespace of its folder or of its group above; a new group needs a line in
   this file first.
2. Inside a namespace, refer to a sibling by its qualified name (`states::menus::CStateMainMenu`), not by a bare
   name from another namespace; a bare sub-namespace name (`savegame::...`) is not allowed outside its parent.
3. A `.cpp` never opens a namespace for a class it does not define; it qualifies the definition
   (`void game::states::campaigns::CStateMDBriefing::Run()`).
4. Moves are separate commits, one group each, with `build.cmd` and `checkrets.py` run before the commit.

## Open questions for the user

- `game::simulation` as a name: alternatives are `game::world` or `game::tick`.
- Whether `states::game` should be `game::screen` (the game screen is also the place the renderer and input live).
- Whether the add-on menus should be `states::addons` or split by add-on (`states::mission_cd`, `states::add_on`).

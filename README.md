# ![](./art/centurion64.png?raw=true) S4Rebuild for The Settlers IV Gold (and German Gold+!)

S4Rebuild makes *The Settlers IV Gold* run properly on a current Windows PC. It is the same game with the same campaigns, rules and savegames, but its graphics now go through OpenGL, it draws crowded maps much faster, and it can use the resolution of your screen.

Nothing in your installation is overwritten. S4Rebuild is one extra program next to the game: it reads the game's files and runs rewritten code in place of the original `S4_Main.exe`.

> **Goal:** keep as much of the original game experience as possible, above all the graphics and the gameplay, and add only better compatibility, slight extensions and bug fixes.

## Contents

- [What is better](#what-is-better)
  - [LAN games on PCs with more than one network](#lan-games-on-pcs-with-more-than-one-network)
  - [A known crash when moving ships](#a-known-crash-when-moving-ships)
  - [Graphics work on current Windows](#graphics-work-on-current-windows-opengl-instead-of-directx)
  - [Much faster drawing](#much-faster-drawing)
  - [Building markers](#building-markers-no-longer-drag-the-game-down)
  - [Your own screen resolution](#your-own-screen-resolution)
  - [Cheats](#cheats)
- [Installation](#installation)
- [A rebuild in progress](#a-rebuild-in-progress)
  - [What to expect](#what-to-expect)
- [For developers](#for-developers)
- [License](#license)

## What is better

### LAN games on PCs with more than one network
On a PC connected to two networks at once, for example by cable and WLAN, the original game may tell the other players an address they cannot reach. The lobby and its chat work, but the game never starts properly: each side waits for the other and then replaces them with a computer player. S4Rebuild picks the address that actually leads to the other player, so you no longer have to switch WLAN off. The PC with two networks needs S4Rebuild.

A second fix for the same situation: after the other players were dropped, the hosting PC could run the game far too fast. It now keeps the normal speed.


### A known crash when moving ships
The original game can stop with `Fatal error: Exception 0xc0000005 at 0x00468bd0` while you move ships. The likely cause, found by reading the game's code: a harbor keeps a ship on its list after that ship is gone, and then reads from it anyway. S4Rebuild now removes such an entry. We could not reproduce the crash, so we cannot confirm that it is gone. If you still see the error, please report it.

### Graphics work on current Windows: OpenGL instead of DirectX
The game was written for DirectDraw and Direct3D 7, which current Windows and graphics drivers handle badly. S4Rebuild draws the game with **OpenGL**: Direct3D is no longer used, and neither is the DirectDraw wrapper `ddraw.dll` for the game picture.

- Hardware rendering (clean shadows) works and is on by default. Software rendering is still available.
- Frames are shown with vsync.
- Alt+Tab minimises the game and brings your desktop resolution back.
- The "entry point not found" dialog that current AMD drivers cause at start (an outdated `DbgHelp.dll` shipped with the game) is gone.

### Much faster drawing

A mission on the first Roman campaign map at 1280x1024, on an AMD Vega 8 (integrated graphics):

| | Time per frame | Frames per second |
|---|---|---|
| With the old DirectDraw | about 330 ms | about 3 |
| With OpenGL | 55 to 73 ms | about 14 to 18 |

14 frames per second is the pace of the game itself at normal speed: the world only changes that often. So the game now keeps up. While you move the mouse, extra frames are drawn in between; on a crowded map at 1920x1080 that was about 54 per second.

Large crowds used to be especially slow because every settler's picture was prepared again for every frame. Pictures are now kept, which cut the drawing time of such a scene from about 36 ms to 9 ms (compared with an earlier S4Rebuild version that still worked like the original).

The game also sleeps when there is nothing new to draw, instead of redrawing the same picture as fast as it can.

### Building markers no longer drag the game down
Selecting a building on a large map showed the building-spot markers slowly and made the frame rate collapse. Now:

- all markers on screen appear at once, also in the corners,
- only the area around your view is searched, not the whole map,
- drawing them is far cheaper: in the worst case measured (1920x1080, zoomed out) a frame went from 113 ms to 47 ms, compared with an earlier S4Rebuild version.

### Your own screen resolution
There is a new **screen mode 4** with a size you choose. It is set in the file `Config\GameSettings.cfg` in the game folder; there is no button for it in the menu.

1. Close the game (it rewrites this file).
2. Open `Config\GameSettings.cfg` in a text editor and change these three lines:
   ```
   Screenmode = 4
   WindowWidth = 2560
   WindowHeight = 1440
   ```
3. Start the game with `S4Rebuild.exe`.

The size must be at least 800x600 and one that your monitor offers. Otherwise the game uses your desktop size instead and tells you so. Choosing another resolution in the graphics menu switches mode 4 off again.

On screens taller than 1024 pixels the map also fills the corner below the side panel, which the original leaves empty.

### Cheats

S4Rebuild adds cheat codes of its own to the ones of the game. To use them in a single-player game:

1. Press Enter to open the chat, type `!incubation2` and press Enter. This is the original game's switch for cheats; it answers "Cheats activated!".
2. Open the chat again and type the cheat.

| Cheat | Effect |
|---|---|
| `!holymoly` | Gives you 100 mana. Type it again for 100 more. |
| `!manacopter` | Spawns a player-controllable manacopter. Acts like a flying ferry and holds up to 8 units. [Screenshot available! 📸](screenshots/manacopter.jpg) |
| `!marcopolo` | Lifts the fog of war. Type it again to bring the fog back; the map stays explored. |
| `!cornucopia` | Fills the input and output stacks of all your buildings to 8 goods. Places reserved for goods that a carrier is already bringing fill when they arrive. Storage yards, trading posts and building sites are not changed. |
| `!tugurium` | New building sites, yours and those of AI players, need no construction: no materials or workers are used, and the building is finished as soon as the settlers have left its ground. Type it again to switch it off. |
| `!god` | Your soldiers, specialists, war machines, ships, carts and towers (lookout tower, guard towers, castle) take no damage, and tower doors cannot be broken, so enemies cannot take your towers. Type it again to switch it off. Civilian settlers and other buildings can still be damaged, and enemy spells that convert or transform units still work. |

These cheats do not work in multiplayer games.

## Installation

You need **The Settlers IV Gold, version 2.50.1516** (for example the GOG release), and Windows 10 or newer, or Windows 7 with the Universal C Runtime update [KB2999226](https://support.microsoft.com/kb/2999226).

**Please buy the original game**, for example on [GOG](https://www.gog.com).

**German Gold+ Edition:** install the official patch to version 2.50.1516 first. The patched exe asks for the game CD as usual, and S4Rebuild keeps that check. The "Die Neue Welt" (Mission CD 2) button and the "Neue Welt!" check box on the random map screen appear when the Mission CD 2 files are installed. S4Rebuild recognises add-ons by their files, so it also shows a "Große Feldzüge" (Mission CD 3) button. If you do not have that add-on, starting one of its missions only asks for its CD.

1. Download `S4Rebuild.exe` from the [nightly release](https://github.com/aBothe/open-s4/releases/tag/nightly).
2. Copy it into the game's `Exe` folder, next to `S4_Main.exe`.
3. Start `S4Rebuild.exe`. Make a shortcut to it if you like. To start a map directly, open a `.map` file with it (in Explorer: "Open with", then pick `S4Rebuild.exe` in the `Exe` folder).

Keep all the other files of the game, including `ddraw.dll`.

**To play the original again**, start the game as you did before. **To uninstall**, delete `S4Rebuild.exe` (and `S4Rebuild.dll`, if an earlier version left one).

Your savegames keep working: the original game can load saves written with S4Rebuild.

If something goes wrong, `S4Rebuild.log` next to it says what happened. Please include it when you report a problem.

## A rebuild in progress

S4Rebuild is a rewrite of the game's program code in C++. None of the code of `S4_Main.exe` runs any more: `S4Rebuild.exe` is the game's process and reads the original exe only as data. That is why the fixes above became possible.

The game also came with its own DLL files. State as of 2026-12-30:

| Part of the original | State |
|---|---|
| `S4_Main.exe` (the game) | rewritten |
| Events, menus and panels, map reading, random map generator, video, sound, graphics, economy of computer players, run-time compiler, screenshot writer | replaced, these DLLs are no longer used (the cursors are still read from `GfxEngine.dll`) |
| Game Channel client | dropped |

Third-party libraries, such as the Bink video player, stay. How the figures are measured: [docs/independence.md](docs/independence.md).

### What to expect
This is work in progress. Single-player campaigns, saving and loading and random maps are what gets tested. Multiplayer has had only a short LAN game between two PCs, both with S4Rebuild. **Windowed mode is untested**, and OpenGL has mainly been tried on AMD graphics.

## For developers
Building from source, the source layout and the technical documents: [DEVELOPMENT.md](DEVELOPMENT.md). Bugs of the original game and how they are handled: [BUGS.md](BUGS.md).

## License
GNU General Public License, version 3 ([LICENSE](LICENSE)).

`S4Rebuild.exe` contains [Lua](https://www.lua.org/) 3.2.1, Copyright (c) 1994-1999 TeCGraf, PUC-Rio, under its own permissive licence ([COPYRIGHT](dependencies/lua-3.2.1/COPYRIGHT)).

`S4Rebuild.exe` contains [miniaudio](https://miniaud.io) by David Reid, public domain or MIT-0 ([LICENSE](dependencies/miniaudio/LICENSE)).

`S4Rebuild.exe` also contains AdvXMLParser 1.1.4, Copyright (c) 1999, 2000 Sebastien Andrivet, under its own permissive licence ([LICENSE](dependencies/advxmlparser-1.1.4/LICENSE)).

S4Rebuild is a fan project. It is not affiliated with the makers or publishers of The Settlers, and you need your own copy of the game.

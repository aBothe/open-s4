# The map editor: S4EditorStandalone

`S4EditorStandalone.exe` is the map editor of *The Settlers IV Gold*, rewritten in C++. It runs no code of the original
`S4Editor.exe` and writes the same map files. Like the rest of this project it is work in progress: keep a copy of maps
you care about.

## Installation

1. Download `S4EditorStandalone.exe` from the [editor nightly release](https://github.com/aBothe/open-s4/releases/tag/editor-nightly).
2. Copy it into the game's `Editor` folder, next to `S4Editor.exe`.
3. Start it.

The original `S4Editor.exe` is not changed and can still be used. Both keep their settings in the same file.

## Differences from the original

### New: the Storage Area
The original has no menu entry for the Storage Area. Here it is under **Place Buildings > Special Buildings**, after the
Marketplace.

It is placed empty: you cannot put goods into it in the editor. The game sets up its goods slots itself.

The original puts eight piles of boards onto a Storage Area in its placement code. S4EditorStandalone does not, because
the game does not count such piles as part of the storage.

### New: the Cart
Under **Place Ships,Carts,Catapults > Place Cart** you can place a **Cart**, which the original editor cannot. It is deleted
like a war machine: with Ctrl, or with **Delete War Machines and Carts**.

### View and controls
- The mouse wheel zooms, one level per notch. Forward zooms in.
- The editor always starts at zoom level 4, not at the level used last.
- At the start, the tool windows are arranged in a column at the left and the map window takes the rest of the screen.
- The controls have the look of current Windows.

### Current Windows
- The map is drawn with OpenGL. No DirectDraw wrapper is needed.
- The editor runs with your normal desktop colour depth. It no longer needs the 16 bit colour compatibility setting.
- The water and other animations keep moving while you move the mouse.

### Saved maps
The original writes a leftover byte of memory into each goods pile record. S4EditorStandalone writes zero there.

## Reporting a problem
The editor writes `S4EditorStandalone.log` next to the exe. Please include it when you report a problem, and copy it before you start the editor again: each start empties it.

## For developers
Building the editor and its source layout: [editor/README.md](../editor/README.md).

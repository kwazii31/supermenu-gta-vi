# SuperMenu

A Windows x64 in-game trainer/menu plugin for the GTA VI LarpCity environment,
built around the ViceHook SDK.

This mod menu is currently pending in aproval from [gta6-mods.fr](https://gta6-mods.fr/en/)

## Features

- Player, vehicle, weapon, world, visual, teleport, protection, NPC, and settings tabs
- Vehicle, wanted-level, clothing, and menu customization controls
- Keyboard and Xbox controller navigation
- Backspace/B submenu and menu back navigation
- Custom menu presets, colors, sizes, shapes, and top artwork
- Catalog and search support for players, vehicles, weapons, and NPCs
- Vehicle spawner sorted by category, then name
- Weapon catalog grouped and alphabetically sorted
- Category cursor and scroll memory
- Nested submenu stack with Backspace/B navigation
- Universal registry search with exact-match ranking
- Configurable navigation repeat, wraparound, animation speed, and reduced motion
- Persistent favorites and feature values
- (not everything works!)

## Controls

| Action | Keyboard | Xbox controller |
|---|---|---|
| Open/close | F4 | View + Y |
| Navigate | Arrow keys or numpad | D-pad |
| Select | Enter or numpad 5 | A |
| Back | Backspace or Escape | B |
| Switch tabs | Left/Right | Left/Right bumper |
| Favorite | F or X | X |
| Search | `/` or Y | Y |

## Build

Requirements: Windows x64, Visual Studio C++ tools, CMake 3.21+, and a compatible
ViceHook SDK build beside this source tree.

```powershell
cmake -S C:\Users\ehjar\Downloads\vicemenu -B C:\Users\ehjar\Downloads\vicemenu\build -A x64
cmake --build C:\Users\ehjar\Downloads\vicemenu\build --config Release
```

This repository contains the SuperMenu plugin source, not the ViceHook loader, game
files, game assets, or private game installation data.

## Easy Install

Run [install.bat](install.bat) from the repository folder. The installer:

- Finds existing `ViceHook.dll` and `SuperMenu.asi` files
- Builds them if CMake, Visual Studio C++ tools, and the ViceHook source are available
- Detects CNF-Larp, LARP City, Vodka, and other known mod folders
- Lets you choose between multiple detected mod folders
- Backs up existing `ViceHook.dll` and `SuperMenu.asi` files
- Warns if the game is still running

For a no-prompt installation:

```bat
install.bat -Auto
```

For an exact target:

```bat
install.bat -ModsDir "C:\full\path\to\mods"
```

For a safe preview:

```bat
install.bat -WhatIf
```

## Safety

This software is experimental and uses undocumented game interfaces. Use it only in
authorized single-player/offline environments. Back up saves before playing bro.
Some features may be unstable or stop working after game
updates.

## License

Im not responsible for any loss of files and stuff idk
MIT License. See [LICENSE](LICENSE).

https://libertycity.net/user/Everett+Jarvis/

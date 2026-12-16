# SuperMenu

A Windows x64 in-game trainer/menu plugin for the GTA VI LarpCity environment,
built around the ViceHook SDK.

## Features

- Player, vehicle, weapon, world, visual, teleport, protection, NPC, and settings tabs
- NPC ESP and nearby-NPC controls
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
- Menyoo-style compact right-side menu layout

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

## Safety

This software is experimental and uses undocumented game interfaces. Use it only in
authorized single-player/offline environments. Back up saves and do not use it in
multiplayer or online play. Some features may be unstable or stop working after game
updates.

## License

MIT License. See [LICENSE](LICENSE).

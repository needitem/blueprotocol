# StarASIA Trainer

A feature-rich trainer for StarASIA with ImGui overlay menu.

> **If you find this project useful, please consider giving it a ⭐ star!**
> It helps others discover this project and motivates further development.

---

## Features

### Movement
- **Speed Multiplier** - Move faster (adjustable 1x-10x)
- **Jump Multiplier** - Jump higher (adjustable 1x-5x)
- **Infinite Dodge** - Unlimited dodge rolls
- **Infinite Stamina** - Never run out of stamina

### Combat
- **Attack Speed** - Faster attack animations (adjustable 1x-5x)
- **Skill Speed** - Faster skill animations
- **Hitbox Modifier** - Expand your attack range or shrink enemy hitboxes

### ESP (Visual Overlays)
- **Chest ESP** - See treasure chests through walls
- **Collectible ESP** - Highlight collectible items
- **Enemy ESP** - Track enemy positions
- **NPC ESP** - Find NPCs easily

### Automation
- **Auto Collect** - Automatically pick up nearby items
- **Auto Fishing** - Fully automated fishing system
  - Fast Bite - Instant fish bites
  - Auto QTE - Perfect timing every time
  - Auto Continue - Continuous fishing
  - Auto Rod/Bait Replacement - Never stop fishing

---

## Installation

### Download
Get the latest release from [Releases](https://github.com/needitem/blueprotocol/releases)

### Usage
1. Launch the game
2. Run `Injector.exe` as Administrator
3. Press **INSERT** to toggle the menu
4. Press **END** to unload

---

## Hotkeys

| Key | Function |
|-----|----------|
| INSERT | Toggle Menu |
| END | Unload DLL |
| Numpad 1 | Toggle Speed (1x ↔ 2x) |
| Numpad 2 | Toggle Jump (1x ↔ 1.5x) |
| Numpad 3 | Toggle Infinite Dodge |
| Numpad 4 | Toggle Infinite Stamina |
| Numpad 5 | Toggle Attack Speed (1x ↔ 2x) |
| Numpad 6 | Toggle Infinite Skills |
| Numpad 7 | Toggle Hitbox Expand (5x) |
| Numpad 8 | Speed +0.5x |
| Numpad 9 | Speed -0.5x |

---

## Building from Source

### Requirements
- Visual Studio 2022
- CMake 3.16+
- Windows SDK

### Build
```powershell
mkdir build && cd build
cmake .. -A x64
cmake --build . --config Release
```

---

## Disclaimer

This project is for educational and research purposes only. Use at your own risk.

---

**⭐ Star this repo if it helped you!**

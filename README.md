# Shadow Abyss

A top-down pixel dungeon crawler written in **C11** and **Raylib 5.5**. Explore randomly generated crypts, open chests for gear, fight off dungeon monsters, and defeat **Malakor, the Abyssal Fiend** on Floor 2 to claim the exit key and escape.

Built by **Avadhut, Raunak, and Anurag**.

---

## Play on Any Windows PC (No Setup Required)

You don't need a compiler, WSL, or any extra libraries to play:

1. Go to the **Releases** page on this GitHub repo and download **`ShadowAbyss-Windows-x64.zip`**.
2. Extract the whole zip folder (keep `game.exe` and the `assets` folder together).
3. Double-click **`game.exe`** to play.

> Want to replay a friend's exact dungeon? Run `game.exe <seed>` from PowerShell or Command Prompt (the current seed is shown on the Game Over, Victory, and `F1` debug screens).

---

## How to Play

1. **Floor 1 — The Crypt:**
   - Search the rooms for **3 treasure chests**. Inside them you'll find:
     - **Boss Room Key** — unlocks the stairs to Floor 2.
     - **Long-Range Bow** — lets you shoot arrows at enemies from a distance.
     - **Extra Life** — increases your max hearts and heals you.
   - Watch out for Chorts, Masked Orcs, and Necromancers lurking in the dark. Once you have the Boss Key, head to the glowing stairs (marked green on the minimap).
2. **Floor 2 — The Demon Lair:**
   - Use the stone pillars as cover against **Malakor**.
   - At half health he enrages, fires spreading fireballs, and summons minions.
   - Defeat him to drop the **Main Exit Key**, grab it, and escape through the north door.

### Controls

| Input | Action |
|---|---|
| `W` `A` `S` `D` or Arrow keys | Move |
| **Left-Click** or `Space` / `J` | Sword attack (Left-Click swings toward your cursor) |
| **Right-Click** or `K` / `F` | Shoot Bow & Arrow (once unlocked from chest) |
| `P` or `Esc` | Pause / Resume |
| `Q` (while paused) | Return to Title screen |
| `M` | Toggle minimap |
| `R` | Start a new dungeon (next seed) |
| `F1` | Toggle debug overlay (hitboxes, FPS, seed) |
| `F11` | Toggle borderless fullscreen |

---

## Build from Source

If you want to modify the code and compile it yourself, CMake automatically fetches **Raylib 5.5** on the first configure.

### Windows (MSYS2 UCRT64: GCC + CMake + Ninja)

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
git clone https://github.com/avadude/shadowRPG.git
cd shadowRPG
cmake --preset windows-release
cmake --build --preset windows-release
.\build\windows-release\game.exe
```

Run the 2,000-seed headless dungeon & simulation test:

```powershell
ctest --test-dir build\windows-release --output-on-failure
```

### Linux / macOS / WSL

```bash
git clone https://github.com/avadude/shadowRPG.git
cd shadowRPG
cmake --preset release
cmake --build --preset release
./build/release/game
```

---

## Project Layout

```text
├── assets/          Spritesheet (0x72), title logo, app icon, and audio files
├── include/         Shared headers (types.h, world.h, engine.h, ui.h, art.h, audio.h)
├── src/
│   ├── main.c       Fixed 60 Hz game loop, input, and state machine
│   ├── world/       BSP dungeon generator, flood-fill check, combat, projectiles, boss AI
│   ├── engine/      320x180 virtual renderer, camera, Y-sort, 2D lightmap, integer scaling
│   └── ui/          Screens, HUD, minimap, sprite atlas loader, file-based audio
└── tests/           Headless worldgen + combat simulation test (2,000 seeds)
```

---

## Credits & License

- Dungeon spritesheet: **0x72 — *16x16 DungeonTileset II*** (CC0, see [0x72_README.txt](assets/0x72_README.txt)).
- Licensed under the [MIT License](LICENSE).

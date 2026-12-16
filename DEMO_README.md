# Shadow RPG: demo level drop-in

One playable level: BSP dungeon, torches with cyan glow, skeleton enemies, key + locked stairs,
HUD, minimap, title / pause / game over / victory screens, synthesised sound effects.
No art or audio files are needed: sprites and sounds are generated in code at start-up.

## Install (about 10 minutes, one person, then push)

```
cd ~/projects/shadowRPG
git switch main && git pull
git switch -c feat/demo-level
unzip -o ~/shadowRPG_demo.zip          # copy the zip into WSL first (see below)
cmake --preset debug
cmake --build --preset debug
./build/debug/game
```

Copy the zip from Windows into WSL: `cp /mnt/c/Users/<you>/Downloads/shadowRPG_demo.zip ~/`

`unzip -o` replaces your old `src/main.c`. Your `CMakeLists.txt` already picks up every `.c` file
under `src/` and `include/` is already on the include path, so nothing else needs editing.
Then: `git add . && git commit -m "feat: playable demo level" && git push -u origin feat/demo-level`.

If the compiler stops on a warning (the Raylib version differs from 5.5), use the same command
with `-Wno-error` added to `target_compile_options(game PRIVATE ...)` in CMakeLists.txt for tonight.

## Controls

WASD / arrows move, SPACE or J attack, P / ESC pause, R new dungeon, M minimap, F1 debug overlay,
F11 fullscreen. `./build/debug/game 1234` replays dungeon seed 1234.

## Who owns what (matches the plan)

| Member | Files |
|---|---|
| Avadhut | src/main.c, src/engine/engine.c (loop, camera, y-sort, lightmap, scaling) |
| Raunak | src/world/world.c (BSP, flood fill, combat, enemy AI), tests/test_worldgen.c |
| Anurag | src/ui/ui.c, src/ui/art.c, src/ui/audio.c, tools/gen_sprites.py |

## Tuning knobs (safe to change tonight)

* Brightness: `ClearBackground((Color){34, 38, 66, 255})` in `engine_build_lightmap` (ambient), light radii next to it.
* Difficulty: `ENEMY_MAX_HP`, `PLAYER_MAX_HP` in include/types.h, `ENEMY_SPEED`, `AGGRO_RANGE` in world.c.
* Dungeon size: `MAP_W`, `MAP_H` in types.h, `MIN_LEAF`, `MAX_DEPTH` in world.c.
* Sprites: edit the pixel maps in tools/gen_sprites.py, then run `python3 tools/gen_sprites.py` from the repo root.

## Test without a window

```
mkdir -p build
gcc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -g -Iinclude \
    tests/test_worldgen.c src/world/world.c -lm -o build/test_worldgen && ./build/test_worldgen
```
It generates 2,000 dungeons, checks every one with the flood fill, then simulates 10 seconds of random play
in each under AddressSanitizer + UBSan. Good to show live: it ends with `PASS`.

## What is real today and what is still planned (say this honestly in the viva)

| Done in this demo | Still planned |
|---|---|
| Virtual 320x180 target scaled 4x, point filter | Render interpolation between fixed steps |
| Fixed 60 Hz simulation loop | Arena + pool allocators (code uses static arrays now) |
| BSP rooms + corridors, seeded RNG, flood-fill check | A* with min-heap (enemies use line of sight now) |
| Y-sorted entities, particles, camera shake | Spatial hash grid, ECS structure-of-arrays |
| 2D lightmap, additive cyan glow, flicker | Raycast shadowcasting / fog of war |
| Melee combat, knockback, i-frames, Idle/Chase/Attack AI | Traps, gates, chests, multi-floor, boss, save/load |
| HUD, minimap, 4 screens, procedural sounds, debug overlay | Real CC0 sprite atlas and CSV stat files |

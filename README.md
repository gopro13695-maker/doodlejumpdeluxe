# Doodle Jump Deluxe

A from-scratch Unreal Engine 5.9 C++ vertical platformer.

## Visual target
A playful, readable cartoon hero and gameplay objects inside a richly lit fantasy sky world: floating grassy stone islands, ancient towers, layered cloudscapes, warm sunlight, collectible coins and expressive original creatures. The reference image is the target for final art direction, not a claim that final assets already exist.

## Current prototype foundation
- UE5 C++ project/module structure (project descriptor targets Unreal Engine 5.9).
- Character pawn with planar left/right movement, air control, a spring-arm camera and a visible placeholder mesh.
- Reusable bounce platform actor with a visible blockout mesh, landing trigger and configurable bounce strength.
- Authored 18-platform opening route for Map 01: Cloud Islands.
- Deterministic spring platforms and coin rewards in the opening route.
- Seeded endless platform generation above the player, with optional spring platforms and coins.
- Cleanup of platforms and pickups left far below the player.
- Camera that follows upward progress without scrolling down when the player falls.
- Rotating coin pickup that awards score to the player.
- Minimal live score HUD with a game-over overlay.
- Fall detection, movement lockout and automatic level restart after three seconds.
- Keyboard movement mapping: A/D and Left/Right.

## First editor setup
1. Install Unreal Engine 5.9 and Visual Studio 2022 with the Game development with C++ workload.
2. Download or clone the feature/sky-islands-map-01 branch.
3. Generate Visual Studio project files from DoodleJumpDeluxe.uproject.
4. Build DoodleJumpDeluxeEditor in Development Editor / Win64.
5. Create and save a Basic level as /Game/Maps/Map_SkyIslands_01.
6. Place PlayerStart at (0, 0, 180) and WorldGenerator at (0, 0, 0).
7. Set the level GameMode to DoodleGameMode and press Play.

See [Docs/MAP_01_SKY_ISLANDS.md](Docs/MAP_01_SKY_ISLANDS.md) for the route layout and [Docs/INSTALL_RU.md](Docs/INSTALL_RU.md) for detailed Russian installation steps.

## Important implementation notes
- The current meshes are Unreal Engine basic shapes used only for a functional blockout. They are not the final stylized hero, sculpted grassy islands, environment, materials or VFX.
- The opening route is authored; the route above it continues procedurally. Difficulty curves, route branching and biome transitions remain future work.
- Coin pickup updates the live score HUD. Persistent high scores, pause/settings and a full save/progression layer are not implemented yet.
- This repository has not yet been compiled or play-tested in an Unreal Editor environment. Treat the code as an initial implementation requiring an editor build and iteration.

## Next milestones
1. Compile and play-test the first vertical slice; fix any engine-version/API issues.
2. Replace blockout meshes with original stylized character and platform assets.
3. Build the floating-island sky environment, lighting, clouds and Niagara effects.
4. Add persistent high scores, pause/settings and progression.
5. Expand into hazards, enemies, power-ups, bosses, biomes, game modes and level tools from the full feature brief.

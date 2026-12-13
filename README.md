# Doodle Jump Deluxe

A from-scratch Unreal Engine 5.9 C++ vertical platformer.

## Visual target
A playful, readable cartoon hero and gameplay objects inside a richly lit fantasy sky world: floating grassy stone islands, ancient towers, layered cloudscapes, warm sunlight, collectible coins and expressive original creatures. The reference image is the target for final art direction, not a claim that final assets already exist.

## Current prototype foundation
- UE5 C++ project/module structure (project descriptor targets Unreal Engine 5.9).
- Character pawn with planar left/right movement, air control, a spring-arm camera and a visible placeholder mesh.
- Reusable bounce platform actor with a visible blockout mesh, landing trigger and configurable bounce strength.
- Seeded starter platform generation plus runtime generation above the player.
- Cleanup of platforms and pickups left far below the player.
- Camera that follows upward progress without scrolling down when the player falls.
- Optional coin placement along the generated route.
- Rotating coin pickup that awards score to the player.
- Minimal live score HUD with a game-over overlay.
- Fall detection, movement lockout and automatic level restart after three seconds.
- Spring platform actor with increased bounce strength.
- Keyboard movement mapping: A/D and Left/Right.

## First editor setup
1. Install Unreal Engine 5.9.
2. Open `DoodleJumpDeluxe.uproject` and let Unreal generate project files.
3. Build the `DoodleJumpDeluxeEditor` target.
4. Create a test level and add a `PlayerStart` at the origin.
5. Add an instance of `WorldGenerator` at the origin. It uses the native platform and coin classes by default and creates the starter route at BeginPlay.
6. Set the level's GameMode to `DoodleGameMode` (the project default is configured in DefaultEngine.ini).
7. Press Play. Use A/D or the arrow keys to move horizontally; landing on platforms launches the character upward.

## Important implementation notes
- The current meshes are Unreal Engine basic shapes used only for a functional blockout. They are not the final stylized hero, sculpted grassy islands, environment, materials or VFX.
- The generator streams platforms above the player and removes old actors below the run. Difficulty curves, route branching and biome transitions remain future work.
- Coin pickup updates the live score HUD. Persistent high scores, pause/settings and a full save/progression layer are not implemented yet.
- This repository has not yet been compiled or play-tested in an Unreal Editor environment. Treat the code as an initial implementation requiring an editor build and iteration.

## Next milestones
1. Compile and play-test the first vertical slice; fix any engine-version/API issues.
2. Replace blockout meshes with original stylized character and platform assets.
3. Build the floating-island sky environment, lighting, clouds and Niagara effects.
4. Add persistent high scores, pause/settings and progression.
5. Expand into hazards, enemies, power-ups, bosses, biomes, game modes and level tools from the full feature brief.

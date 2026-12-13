# Doodle Jump Deluxe

A from-scratch Unreal Engine 5.9 C++ vertical platformer.

## Current visual integration

This branch can use locally installed Fab assets when present:

- Manzanito: skeletal mesh, physics asset and seven animation sequences.
- Iceland Environment: large decorative floating islands and a distant mountain layer, created once by the separate sky-island backdrop actor.
- GrassMat: applied only to the large decorative island tops. It is not assigned to the small gameplay tiles.
- Unreal Engine sky system: Sky Atmosphere, an atmosphere-enabled sun light, Volumetric Clouds using the engine cloud material, Sky Light and distance fog are created only when the level does not already contain them.

Gameplay platforms remain small, simple tiles. Their visual mesh and top-only landing trigger are separate from the distant island scenery. Decorative islands have no collision and are not spawned once per gameplay platform.

Marketplace source assets are intentionally not stored in this public source repository. Install them through Fab in the project using the original content paths documented in Docs/ART_INTEGRATION_RU.md.

## Gameplay foundation

- C++ character pawn with camera-relative horizontal controls.
- Increased horizontal movement cap to 850 uu/s and stronger acceleration, while retaining air braking.
- One-way platform landing: visual gameplay tiles have no blocking collision; a thin top-surface overlap sensor triggers the bounce.
- Seeded endless platform generation, optional spring platforms and coin pickups.
- Camera follows upward progress without scrolling down when the player falls.
- Score HUD, fall detection, movement lockout and automatic level restart.

## Visual implementation notes

- The Manzanito character uses its supplied idle, jump, fall, land, run and walk sequences through Unreal single-node animation playback. A separate Animation Blueprint is not required for this first integration pass.
- The sky-island backdrop is a separate actor spawned once by WorldGenerator. It uses hierarchical instanced static meshes for large decorative islands and a distant mountain silhouette layer.
- GrassMat is reserved for decorative island tops. Small gameplay tiles are restored to the original simple cube visual.
- The background actor follows vertical player progress to keep the distant scenery in view; its decorative meshes have collision disabled.
- The environment setup preserves existing sky, sun, cloud, skylight and fog actors. Missing components are created at runtime.

## First editor setup

1. Install Unreal Engine 5.9 and Visual Studio 2022 with the Game development with C++ workload.
2. Clone branch feature/github-release-auto-updater.
3. Install the optional Fab assets listed in Docs/ART_INTEGRATION_RU.md into the project with their original /Game paths.
4. Generate Visual Studio project files from DoodleJumpDeluxe.uproject.
5. Build and launch the editor target, then open the saved gameplay map and press Play.

## Important implementation notes

- This repository contains C++ source and documentation, not the original Fab asset packages. Do not redistribute raw marketplace .uasset files in this public repository unless the applicable Fab license expressly permits it.
- The changes are source-level integration only. They have not been compiled or visually validated inside the user's Unreal Editor session; the first local build is still required.
- Volumetric clouds and real-time Sky Light capture can affect performance. If frame rate is too low, reduce cloud view/shadow sample scales or disable real-time Sky Light capture in the environment actor.
- Keep playable collision triggers independent from decorative environment meshes.

## Next milestones

1. Compile and visually inspect the separate sky-island backdrop in the Unreal Editor.
2. Refine the decorative island composition, cloud density and light direction from an in-game camera screenshot.
3. Refine animation transitions for the Doodle character.
4. Add persistent high scores, pause/settings and progression.
5. Expand into hazards, enemies, power-ups, bosses, biomes and additional game modes.

# Doodle Jump Deluxe

A from-scratch Unreal Engine 5.9 C++ vertical platformer.

## Current visual integration

This branch can use locally installed Fab assets when present:

- Manzanito: skeletal mesh, physics asset and seven animation sequences.
- Iceland Environment: plateau mesh and eroded mountain mesh for compound floating platforms.
- GrassMat: a grass material instance applied to the visible plateau surface.

Marketplace source assets are intentionally not stored in this public source repository. Install them through Fab in the project using the original content paths documented in Docs/ART_INTEGRATION_RU.md. When an optional asset is absent, C++ fallback geometry keeps the project loadable.

## Gameplay foundation

- C++ character pawn with camera-relative horizontal controls.
- Increased horizontal movement cap to 850 uu/s and stronger acceleration, while retaining air braking.
- One-way platform landing: visible meshes have no blocking collision; a thin top-surface overlap sensor triggers the bounce.
- Seeded endless platform generation, optional spring platforms and coin pickups.
- Camera follows upward progress without scrolling down when the player falls.
- Score HUD, fall detection, movement lockout and automatic level restart.

## Visual implementation notes

- The Manzanito character uses its supplied idle, jump, fall, land, run and walk sequences through Unreal single-node animation playback. A separate Animation Blueprint is not required for this first integration pass.
- Floating platforms use the Iceland plateau as their visual top and the eroded mountain mesh as the underside. The landing sensor remains independent from visual geometry.
- GrassMat changes the plateau surface material. It does not create individual grass blades; foliage geometry can be added in a later art pass.
- Meshes are fitted to a target size using asset bounds. Final scale, offset and material tuning must be visually checked in the Unreal Editor.

## First editor setup

1. Install Unreal Engine 5.9 and Visual Studio 2022 with the Game development with C++ workload.
2. Clone branch feature/github-release-auto-updater.
3. Install the optional Fab assets listed in Docs/ART_INTEGRATION_RU.md into the project with their original /Game paths.
4. Generate Visual Studio project files from DoodleJumpDeluxe.uproject.
5. Build and launch the editor target, then open the saved gameplay map and press Play.

## Important implementation notes

- This repository contains C++ source and documentation, not the original Fab asset packages. Do not redistribute raw marketplace .uasset files in this public repository unless the applicable Fab license expressly permits it.
- The imported asset integration has not been compiled or visually validated in an Unreal Editor session by the assistant. Check the first build and inspect the resulting character/platform scale in the editor before continuing.
- Keep playable collision triggers independent from high-detail art meshes.

## Next milestones

1. Compile and play-test the first visual integration; adjust character scale/offset and island fit.
2. Add a dedicated sky setup, volumetric clouds, lighting and foliage.
3. Refine animation transitions for the Doodle character.
4. Add persistent high scores, pause/settings and progression.
5. Expand into hazards, enemies, power-ups, bosses, biomes and additional game modes.

# Doodle Jump Deluxe

A from-scratch Unreal Engine 5 C++ vertical platformer.

## Visual direction
A playful, readable cartoon character and gameplay objects set inside a richly lit, atmospheric 3D fantasy world. Floating grassy stone islands, towering ruins, volumetric-feeling cloudscapes, warm sunlight, collectible coins and expressive original creatures define the target look.

## Current foundation
- UE5 C++ project/module structure.
- Character pawn with planar movement, air control and spring-arm camera.
- Reusable bounce platform actor with configurable strength and one-shot behavior.
- Keyboard movement mapping (A/D and arrow keys).

## Controls
- A / D or Left / Right: move horizontally.
- Jumping is automatic when landing on a bounce platform.

## Build
1. Install Unreal Engine 5.4 or newer.
2. Open `DoodleJumpDeluxe.uproject` and allow project files to be generated.
3. Build the `DoodleJumpDeluxeEditor` target in your IDE.
4. Create a test map, add a PlayerStart and platform actors, and assign simple meshes in the editor.

## Development status
This repository contains the initial code foundation only. Visual assets, world generation, HUD, progression, additional worlds and the remaining systems in the master feature brief are not yet implemented or tested.
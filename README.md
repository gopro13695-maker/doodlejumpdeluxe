# Doodle Jump Deluxe

Unreal Engine 5.9 C++ vertical platformer.

## Visual direction

The target art direction is premium stylized realism: cute readable gameplay characters, small mossy floating rock islands, warm sunlight, high-altitude clouds, and distant fantasy stone ruins.

### Floating gameplay islands

- Every gameplay platform is now a procedural floating-island mesh with three separate sections: irregular rock body, uneven grass cap, and actual grass blade geometry.
- The rock section uses a suitable installed material discovered under /Game/Iceland_Environment/Materials; the Iceland eroded mountain mesh material is the fallback.
- The turf and blade sections use /Game/GrassMat/Materials/IM_GrassMat_Inst1.
- The decorative mesh has no collision. The landing sensor is a separate thin overlap box, preserving one-way upward passage and downward bounce.
- Spring platforms have a procedural helix coil and a separate landing pad.

### Background world

- ASkyIslandBackdrop creates large floating islands using the same mesh builder, but with larger proportions and more grass geometry.
- Distant stone towers, broken battlements and a few windmill silhouettes create the ruined-fantasy skyline.
- Sky Atmosphere, Volumetric Clouds, Sky Light, a warm directional sun and atmospheric fog are created only when the level does not already contain them.
- The backdrop follows player movement at a slower vertical rate to create parallax.

### Existing assets

- Manzanito skeletal mesh, Physics Asset and seven animation sequences are loaded from their existing /Game/Manzanito paths.
- Iceland Environment supplies the stone material and texture library.
- GrassMat supplies the grass surface material.
- The coin uses the best available gold/bronze/metal material discovered under /Game, with metal fallback.

## Build requirements

- Unreal Engine 5.9
- Visual Studio 2022 with the Game development with C++ workload
- The built-in ProceduralMeshComponent plugin (enabled in DoodleJumpDeluxe.uproject)
- Fab content installed in the project at the paths documented in Docs/ART_INTEGRATION_RU.md

## First local validation

1. Close Unreal Editor.
2. Update branch feature/github-release-auto-updater.
3. Regenerate project files if Visual Studio reports stale project metadata.
4. Build DoodleJumpDeluxeEditor, Development, Win64.
5. Launch with F5, start the gameplay map and inspect a normal platform, a spring platform, the coin, and the distant skyline.
6. Confirm that the thin landing trigger still permits upward pass-through and bounces on descent.

## Important limits

- Marketplace .uasset files are not included in this public source repository. Install them through Fab and keep the original licenses.
- The source integration has not been compiled or visually inspected inside the user's local Unreal Editor session. The user must run the first local build and review a gameplay screenshot before the art can be called final.
- ProceduralMeshComponent is an Unreal Engine runtime plugin. Geometry is generated at play time; it is not baked into reusable static .uasset meshes.
- If the scanned material folder does not contain a suitable rock material, the builder falls back to the material assigned to SM_Iceland_Eroded_Mountain.

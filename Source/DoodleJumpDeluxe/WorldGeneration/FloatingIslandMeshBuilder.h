#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UProceduralMeshComponent;

struct FFloatingIslandMeshSection
{
    TArray<FVector> Vertices;
    TArray<int32> Triangles;
    TArray<FVector> Normals;
    TArray<FVector2D> UVs;
    TArray<FLinearColor> Colors;
};

struct FFloatingIslandMeshData
{
    FFloatingIslandMeshSection Rock;
    FFloatingIslandMeshSection Turf;
    FFloatingIslandMeshSection GrassBlades;
};

namespace FloatingIslandMeshBuilder
{
    // Builds a rounded, layered rock island with a separate uneven grass cap
    // and real grass blade geometry. Dimensions are Unreal centimeters.
    void Build(float RadiusX, float RadiusY, float Depth, int32 Seed,
        int32 GrassBladeCount, FFloatingIslandMeshData& OutData);

    // Adds the generated sections to a ProceduralMeshComponent.
    void Apply(UProceduralMeshComponent* Mesh, const FFloatingIslandMeshData& Data,
        UMaterialInterface* RockMaterial, UMaterialInterface* TurfMaterial,
        UMaterialInterface* GrassMaterial);

    // Loads the best matching installed Fab materials. These functions cache
    // their result; callers should keep the returned materials on components.
    UMaterialInterface* LoadRockMaterial();
    UMaterialInterface* LoadTurfMaterial();
    UMaterialInterface* LoadGrassMaterial();
    UMaterialInterface* LoadMetalMaterial();
    UMaterialInterface* LoadWoodMaterial();
    UMaterialInterface* LoadRedMaterial();
    UMaterialInterface* LoadGoldMaterial();
}

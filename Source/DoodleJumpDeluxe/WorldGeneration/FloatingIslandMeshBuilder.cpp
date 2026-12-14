#include "FloatingIslandMeshBuilder.h"

#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Modules/ModuleManager.h"
#include "ProceduralMeshComponent.h"
#include "UObject/UObjectGlobals.h"

namespace
{
    void AddTriangle(FFloatingIslandMeshSection& Section, int32 A, int32 B, int32 C)
    {
        Section.Triangles.Add(A);
        Section.Triangles.Add(B);
        Section.Triangles.Add(C);
    }

    void RebuildNormals(FFloatingIslandMeshSection& Section)
    {
        Section.Normals.Init(FVector::ZeroVector, Section.Vertices.Num());

        for (int32 Index = 0; Index + 2 < Section.Triangles.Num(); Index += 3)
        {
            const int32 A = Section.Triangles[Index];
            const int32 B = Section.Triangles[Index + 1];
            const int32 C = Section.Triangles[Index + 2];

            if (!Section.Vertices.IsValidIndex(A) ||
                !Section.Vertices.IsValidIndex(B) ||
                !Section.Vertices.IsValidIndex(C))
            {
                continue;
            }

            const FVector Normal = FVector::CrossProduct(
                Section.Vertices[B] - Section.Vertices[A],
                Section.Vertices[C] - Section.Vertices[A]).GetSafeNormal();

            Section.Normals[A] += Normal;
            Section.Normals[B] += Normal;
            Section.Normals[C] += Normal;
        }

        for (FVector& Normal : Section.Normals)
        {
            Normal = Normal.GetSafeNormal();
            if (Normal.IsNearlyZero())
            {
                Normal = FVector::UpVector;
            }
        }
    }

    void AddBlade(FFloatingIslandMeshSection& Section, const FVector& Base,
        const FVector& Side, const FVector& Lean, float Height,
        const FLinearColor& Color)
    {
        const FVector Left = Base - Side;
        const FVector Right = Base + Side;
        const FVector Tip = Base + Lean + FVector(0.0f, 0.0f, Height);

        const int32 Start = Section.Vertices.Num();

        // Front face.
        Section.Vertices.Add(Left);
        Section.Vertices.Add(Right);
        Section.Vertices.Add(Tip);
        Section.UVs.Add(FVector2D(0.0f, 0.0f));
        Section.UVs.Add(FVector2D(1.0f, 0.0f));
        Section.UVs.Add(FVector2D(0.5f, 1.0f));
        Section.Colors.Add(Color);
        Section.Colors.Add(Color);
        Section.Colors.Add(Color);
        AddTriangle(Section, Start, Start + 1, Start + 2);

        // Back face has its own vertices so both sides are lit correctly.
        Section.Vertices.Add(Left);
        Section.Vertices.Add(Tip);
        Section.Vertices.Add(Right);
        Section.UVs.Add(FVector2D(0.0f, 0.0f));
        Section.UVs.Add(FVector2D(0.5f, 1.0f));
        Section.UVs.Add(FVector2D(1.0f, 0.0f));
        Section.Colors.Add(Color);
        Section.Colors.Add(Color);
        Section.Colors.Add(Color);
        AddTriangle(Section, Start + 3, Start + 4, Start + 5);
    }

    int32 ScoreMaterialName(FString Name, const TArray<FString>& Keywords)
    {
        Name.ToLowerInline();
        int32 Score = 0;

        for (int32 Index = 0; Index < Keywords.Num(); ++Index)
        {
            if (Name.Contains(Keywords[Index]))
            {
                Score += 100 - Index * 4;
            }
        }

        if (Name.StartsWith(TEXT("MI_")) || Name.StartsWith(TEXT("M_")))
        {
            Score += 8;
        }
        if (Name.Contains(TEXT("master")) || Name.Contains(TEXT("function")))
        {
            Score -= 20;
        }
        if (Name.Contains(TEXT("landscape")))
        {
            Score -= 12;
        }

        return Score;
    }

    using FMaterialCacheEntry = TPair<FString, TWeakObjectPtr<UMaterialInterface>>;

    const TArray<FMaterialCacheEntry>& GetMaterialCandidates(const FString& Directory)
    {
        // Asset Registry lookups are shared by all material selectors. Avoid
        // rescanning and loading the same project materials for each platform.
        static TMap<FString, TArray<FMaterialCacheEntry>> MaterialCache;
        if (const TArray<FMaterialCacheEntry>* Existing = MaterialCache.Find(Directory))
        {
            return *Existing;
        }

        TArray<FMaterialCacheEntry> NewEntries;
        TArray<FMaterialCacheEntry>& CachedEntries = MaterialCache.Add(Directory, MoveTemp(NewEntries));
        FAssetRegistryModule& RegistryModule =
            FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));

        TArray<FAssetData> Assets;
        RegistryModule.Get().GetAssetsByPath(FName(*Directory), Assets, true, false);

        for (const FAssetData& AssetData : Assets)
        {
            const FString ClassName = AssetData.AssetClassPath.GetAssetName().ToString();
            if (ClassName != TEXT("Material") &&
                ClassName != TEXT("MaterialInstanceConstant"))
            {
                continue;
            }

            if (UMaterialInterface* Candidate = Cast<UMaterialInterface>(AssetData.GetAsset()))
            {
                CachedEntries.Emplace(AssetData.AssetName.ToString(), Candidate);
            }
        }

        return CachedEntries;
    }

    UMaterialInterface* FindMaterial(const FString& Directory,
        const TArray<FString>& Keywords,
        const TArray<FString>& ExcludedKeywords = TArray<FString>())
    {
        UMaterialInterface* BestMaterial = nullptr;
        int32 BestScore = 0;

        for (const FMaterialCacheEntry& Entry : GetMaterialCandidates(Directory))
        {
            FString LowerName = Entry.Key;
            LowerName.ToLowerInline();

            bool bExcluded = false;
            for (const FString& ExcludedKeyword : ExcludedKeywords)
            {
                if (LowerName.Contains(ExcludedKeyword))
                {
                    bExcluded = true;
                    break;
                }
            }
            if (bExcluded)
            {
                continue;
            }

            UMaterialInterface* Candidate = Entry.Value.Get();
            if (!Candidate)
            {
                continue;
            }

            const int32 Score = ScoreMaterialName(Entry.Key, Keywords);
            if (Score > BestScore)
            {
                BestScore = Score;
                BestMaterial = Candidate;
            }
        }

        return BestMaterial;
    }
}

namespace FloatingIslandMeshBuilder
{
    void Build(float RadiusX, float RadiusY, float Depth, int32 Seed,
        int32 GrassBladeCount, FFloatingIslandMeshData& OutData)
    {
        OutData = FFloatingIslandMeshData();

        RadiusX = FMath::Max(40.0f, RadiusX);
        RadiusY = FMath::Max(35.0f, RadiusY);
        Depth = FMath::Max(24.0f, Depth);

        FRandomStream Random(Seed);
        const int32 Segments = 48;

        // A broad, irregular shoulder gives each island a rounded stone lip.
        const float RingRadius[] = { 0.91f, 1.00f, 1.055f, 0.96f, 0.76f, 0.43f };
        const float RingZ[] = { -1.0f, -7.0f, -Depth * 0.28f, -Depth * 0.58f, -Depth * 0.84f, -Depth };
        const int32 RingCount = UE_ARRAY_COUNT(RingRadius);

        TArray<float> AngularNoise;
        AngularNoise.SetNum(Segments);
        for (int32 Segment = 0; Segment < Segments; ++Segment)
        {
            AngularNoise[Segment] = Random.FRandRange(-0.055f, 0.055f);
        }

        for (int32 Ring = 0; Ring < RingCount; ++Ring)
        {
            for (int32 Segment = 0; Segment < Segments; ++Segment)
            {
                const float Angle = 2.0f * PI * Segment / Segments;
                const float ShapeNoise =
                    1.0f + AngularNoise[Segment]
                    + 0.035f * FMath::Sin(Angle * 3.0f + Seed * 0.013f)
                    + 0.022f * FMath::Sin(Angle * 7.0f - Seed * 0.021f);

                const float Radius = RingRadius[Ring] * ShapeNoise;
                const float X = FMath::Cos(Angle) * RadiusX * Radius;
                const float Y = FMath::Sin(Angle) * RadiusY * Radius;
                const float Z = RingZ[Ring]
                    + FMath::Sin(Angle * 5.0f + Seed * 0.03f) * (Ring == 0 ? 1.5f : 3.0f)
                    + Random.FRandRange(-1.3f, 1.3f);

                OutData.Rock.Vertices.Add(FVector(X, Y, Z));
                OutData.Rock.UVs.Add(FVector2D(
                    (static_cast<float>(Segment) / Segments) * 3.5f,
                    (static_cast<float>(Ring) / (RingCount - 1)) * 2.0f));

                const float Shade = Random.FRandRange(0.72f, 1.0f);
                OutData.Rock.Colors.Add(FLinearColor(Shade, Shade * 0.99f, Shade * 0.94f, 1.0f));
            }
        }

        for (int32 Ring = 0; Ring < RingCount - 1; ++Ring)
        {
            for (int32 Segment = 0; Segment < Segments; ++Segment)
            {
                const int32 Next = (Segment + 1) % Segments;
                const int32 A = Ring * Segments + Segment;
                const int32 B = Ring * Segments + Next;
                const int32 C = (Ring + 1) * Segments + Segment;
                const int32 D = (Ring + 1) * Segments + Next;

                AddTriangle(OutData.Rock, A, C, B);
                AddTriangle(OutData.Rock, B, C, D);
            }
        }

        const int32 BottomCenter = OutData.Rock.Vertices.Add(FVector(0.0f, 0.0f, -Depth - 3.0f));
        OutData.Rock.UVs.Add(FVector2D(0.5f, 0.5f));
        OutData.Rock.Colors.Add(FLinearColor(0.72f, 0.70f, 0.66f, 1.0f));
        const int32 BottomRingStart = (RingCount - 1) * Segments;
        for (int32 Segment = 0; Segment < Segments; ++Segment)
        {
            const int32 Next = (Segment + 1) % Segments;
            AddTriangle(OutData.Rock, BottomRingStart + Segment, BottomCenter, BottomRingStart + Next);
        }

        // Separate turf cap with a subtly uneven surface, not a flat cube lid.
        const int32 TurfSegments = 48;
        const float TurfRings[] = { 0.28f, 0.56f, 0.80f, 0.96f };
        const int32 TurfRingCount = UE_ARRAY_COUNT(TurfRings);

        OutData.Turf.Vertices.Add(FVector(0.0f, 0.0f, 1.4f));
        OutData.Turf.UVs.Add(FVector2D(0.5f, 0.5f));
        OutData.Turf.Colors.Add(FLinearColor::White);

        for (int32 Ring = 0; Ring < TurfRingCount; ++Ring)
        {
            for (int32 Segment = 0; Segment < TurfSegments; ++Segment)
            {
                const float Angle = 2.0f * PI * Segment / TurfSegments;
                const float Noise = 1.0f
                    + 0.018f * FMath::Sin(Angle * 4.0f + Seed * 0.02f)
                    + 0.012f * FMath::Sin(Angle * 9.0f - Seed * 0.017f);

                const float X = FMath::Cos(Angle) * RadiusX * 0.91f * TurfRings[Ring] * Noise;
                const float Y = FMath::Sin(Angle) * RadiusY * 0.91f * TurfRings[Ring] * Noise;
                const float Z = 0.4f + FMath::Sin(Angle * 5.0f + Ring) * 1.0f
                    + Random.FRandRange(-0.55f, 0.55f);

                OutData.Turf.Vertices.Add(FVector(X, Y, Z));
                OutData.Turf.UVs.Add(FVector2D(0.5f + X / (RadiusX * 1.85f),
                    0.5f + Y / (RadiusY * 1.85f)));
                OutData.Turf.Colors.Add(FLinearColor(
                    Random.FRandRange(0.88f, 1.0f),
                    Random.FRandRange(0.92f, 1.0f),
                    Random.FRandRange(0.82f, 0.96f), 1.0f));
            }
        }

        const int32 FirstRingStart = 1;
        for (int32 Segment = 0; Segment < TurfSegments; ++Segment)
        {
            const int32 Next = (Segment + 1) % TurfSegments;
            AddTriangle(OutData.Turf, 0, FirstRingStart + Segment, FirstRingStart + Next);
        }

        for (int32 Ring = 0; Ring < TurfRingCount - 1; ++Ring)
        {
            const int32 InnerStart = FirstRingStart + Ring * TurfSegments;
            const int32 OuterStart = InnerStart + TurfSegments;
            for (int32 Segment = 0; Segment < TurfSegments; ++Segment)
            {
                const int32 Next = (Segment + 1) % TurfSegments;
                const int32 A = InnerStart + Segment;
                const int32 B = OuterStart + Segment;
                const int32 C = InnerStart + Next;
                const int32 D = OuterStart + Next;

                AddTriangle(OutData.Turf, A, B, C);
                AddTriangle(OutData.Turf, C, B, D);
            }
        }

        // Real geometric grass tufts around the top surface silhouette.
        const int32 SafeBladeCount = FMath::Max(0, GrassBladeCount);
        for (int32 Blade = 0; Blade < SafeBladeCount; ++Blade)
        {
            const float Angle = Random.FRandRange(0.0f, 2.0f * PI);
            // Keep most tufts around the silhouette, with a smaller inner
            // population so the turf reads as a lush island rather than a lawn.
            const float Radial = Random.FRand() < 0.72f
                ? Random.FRandRange(0.65f, 0.98f)
                : FMath::Sqrt(Random.FRand()) * 0.78f;
            const float X = FMath::Cos(Angle) * RadiusX * 0.93f * Radial;
            const float Y = FMath::Sin(Angle) * RadiusY * 0.93f * Radial;
            const FVector Base(X, Y, 2.0f + Random.FRandRange(-0.5f, 1.2f));

            const float BladeHeight = Random.FRandRange(RadiusX * 0.075f, RadiusX * 0.145f);
            const float BladeWidth = Random.FRandRange(RadiusX * 0.009f, RadiusX * 0.018f);
            const FVector Side(-FMath::Sin(Angle), FMath::Cos(Angle), 0.0f);
            const FVector Lean = FVector(FMath::Cos(Angle + 0.7f), FMath::Sin(Angle + 0.7f), 0.0f)
                * Random.FRandRange(0.5f, RadiusX * 0.018f);

            const FLinearColor Color(
                Random.FRandRange(0.34f, 0.52f),
                Random.FRandRange(0.68f, 0.88f),
                Random.FRandRange(0.12f, 0.28f), 1.0f);

            AddBlade(OutData.GrassBlades, Base, Side * BladeWidth, Lean, BladeHeight, Color);

            // A crossed, shorter blade makes each tuft read as a small clump
            // instead of a sparse row of flat cards.
            const FVector SideCross(-Side.Y, Side.X, 0.0f);
            AddBlade(OutData.GrassBlades, Base + FVector(0.0f, 0.0f, 0.2f),
                SideCross * BladeWidth * 0.78f, -Lean * 0.45f,
                BladeHeight * 0.76f, Color * FLinearColor(0.96f, 1.0f, 0.90f, 1.0f));
        }

        RebuildNormals(OutData.Rock);
        RebuildNormals(OutData.Turf);
        RebuildNormals(OutData.GrassBlades);
    }

    void Apply(UProceduralMeshComponent* Mesh, const FFloatingIslandMeshData& Data,
        UMaterialInterface* RockMaterial, UMaterialInterface* TurfMaterial,
        UMaterialInterface* GrassMaterial)
    {
        if (!Mesh)
        {
            return;
        }

        Mesh->ClearAllMeshSections();
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCastShadow(true);

        const TArray<FProcMeshTangent> EmptyTangents;
        if (!Data.Rock.Vertices.IsEmpty())
        {
            Mesh->CreateMeshSection_LinearColor(0, Data.Rock.Vertices, Data.Rock.Triangles,
                Data.Rock.Normals, Data.Rock.UVs, Data.Rock.Colors, EmptyTangents, false);
            if (RockMaterial) Mesh->SetMaterial(0, RockMaterial);
        }

        if (!Data.Turf.Vertices.IsEmpty())
        {
            Mesh->CreateMeshSection_LinearColor(1, Data.Turf.Vertices, Data.Turf.Triangles,
                Data.Turf.Normals, Data.Turf.UVs, Data.Turf.Colors, EmptyTangents, false);
            if (TurfMaterial) Mesh->SetMaterial(1, TurfMaterial);
            else if (RockMaterial) Mesh->SetMaterial(1, RockMaterial);
        }

        if (!Data.GrassBlades.Vertices.IsEmpty())
        {
            Mesh->CreateMeshSection_LinearColor(2, Data.GrassBlades.Vertices, Data.GrassBlades.Triangles,
                Data.GrassBlades.Normals, Data.GrassBlades.UVs, Data.GrassBlades.Colors, EmptyTangents, false);
            if (GrassMaterial) Mesh->SetMaterial(2, GrassMaterial);
        }
    }

    UMaterialInterface* LoadRockMaterial()
    {
        static TWeakObjectPtr<UMaterialInterface> CachedMaterial;
        if (CachedMaterial.IsValid())
        {
            return CachedMaterial.Get();
        }

        const TArray<FString> Keywords =
        {
            TEXT("stone"), TEXT("rock"), TEXT("eroded"), TEXT("moss"),
            TEXT("mountain"), TEXT("cliff"), TEXT("dirt")
        };

        // Prefer the material already authored on the installed Iceland rock mesh.
        // This avoids accidentally selecting an unrelated dark landscape material
        // merely because its asset name contains a broad keyword such as "rock".
        UStaticMesh* RockMesh = Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), nullptr,
            TEXT("/Game/Iceland_Environment/Static_Meshes/SM_Iceland_Mountain_02.SM_Iceland_Mountain_02")));
        if (RockMesh && RockMesh->GetStaticMaterials().Num() > 0)
        {
            CachedMaterial = RockMesh->GetMaterial(0);
        }

        if (!CachedMaterial.IsValid())
        {
            UStaticMesh* ErodedRockMesh = Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticMesh::StaticClass(), nullptr,
                TEXT("/Game/Iceland_Environment/Static_Meshes/SM_Iceland_Eroded_Mountain.SM_Iceland_Eroded_Mountain")));
            if (ErodedRockMesh && ErodedRockMesh->GetStaticMaterials().Num() > 0)
            {
                CachedMaterial = ErodedRockMesh->GetMaterial(0);
            }
        }

        if (!CachedMaterial.IsValid())
        {
            CachedMaterial = FindMaterial(TEXT("/Game/Iceland_Environment/Materials"), Keywords);
        }

        if (!CachedMaterial.IsValid())
        {
            CachedMaterial = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr,
                TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial")));
        }

        if (CachedMaterial.IsValid())
        {
            UE_LOG(LogTemp, Log, TEXT("FloatingIslandMeshBuilder: selected rock material %s."),
                *CachedMaterial->GetPathName());
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("FloatingIslandMeshBuilder: no rock material could be loaded."));
        }

        return CachedMaterial.Get();
    }

    UMaterialInterface* LoadTurfMaterial()
    {
        static TWeakObjectPtr<UMaterialInterface> CachedMaterial;
        if (CachedMaterial.IsValid())
        {
            return CachedMaterial.Get();
        }

        // Ground cover must use a terrain material, not the instanced grass
        // blade material. GrassMat is reserved for the separate blade section.
        const TArray<FString> Keywords =
        {
            TEXT("grass"), TEXT("ground"), TEXT("moss"), TEXT("forest"),
            TEXT("dirt"), TEXT("terrain"), TEXT("soil"), TEXT("earth")
        };
        const TArray<FString> ExcludedKeywords =
        {
            TEXT("function"), TEXT("master"), TEXT("landscapegrass"),
            TEXT("foliage"), TEXT("leaves"), TEXT("leaf")
        };

        // Prefer an installed grass/moss ground material found in Iceland's
        // material library. The plateau mesh's first material is only a fallback.
        CachedMaterial = FindMaterial(
            TEXT("/Game/Iceland_Environment/Materials"), Keywords, ExcludedKeywords);

        if (!CachedMaterial.IsValid())
        {
            UStaticMesh* PlateauMesh = Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), nullptr,
                TEXT("/Game/Iceland_Environment/Static_Meshes/SM_Iceland_Plateus_01.SM_Iceland_Plateus_01")));
            if (PlateauMesh && PlateauMesh->GetStaticMaterials().Num() > 0)
            {
                CachedMaterial = PlateauMesh->GetMaterial(0);
            }
        }

        if (!CachedMaterial.IsValid())
        {
            CachedMaterial = LoadRockMaterial();
        }

        if (CachedMaterial.IsValid())
        {
            UE_LOG(LogTemp, Log, TEXT("FloatingIslandMeshBuilder: selected turf material %s."),
                *CachedMaterial->GetPathName());
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("FloatingIslandMeshBuilder: no turf material could be loaded."));
        }

        return CachedMaterial.Get();
    }

    UMaterialInterface* LoadGrassMaterial()
    {
        static TWeakObjectPtr<UMaterialInterface> CachedMaterial;
        if (CachedMaterial.IsValid())
        {
            return CachedMaterial.Get();
        }

        CachedMaterial = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr,
            TEXT("/Game/GrassMat/Materials/IM_GrassMat_Inst1.IM_GrassMat_Inst1")));

        if (CachedMaterial.IsValid())
        {
            UE_LOG(LogTemp, Log, TEXT("FloatingIslandMeshBuilder: loaded GrassMat %s."),
                *CachedMaterial->GetPathName());
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("FloatingIslandMeshBuilder: GrassMat asset is missing."));
        }

        return CachedMaterial.Get();
    }

    UMaterialInterface* LoadMetalMaterial()
    {
        static TWeakObjectPtr<UMaterialInterface> CachedMaterial;
        if (CachedMaterial.IsValid())
        {
            return CachedMaterial.Get();
        }

        const TArray<FString> Keywords =
        {
            TEXT("metal"), TEXT("steel"), TEXT("silver"), TEXT("iron"), TEXT("bronze")
        };
        CachedMaterial = FindMaterial(TEXT("/Game"), Keywords);
        if (!CachedMaterial.IsValid())
        {
            CachedMaterial = LoadRockMaterial();
        }
        return CachedMaterial.Get();
    }

    UMaterialInterface* LoadGoldMaterial()
    {
        static TWeakObjectPtr<UMaterialInterface> CachedMaterial;
        if (CachedMaterial.IsValid())
        {
            return CachedMaterial.Get();
        }

        const TArray<FString> Keywords =
        {
            TEXT("gold"), TEXT("coin"), TEXT("bronze"), TEXT("brass"), TEXT("metal")
        };
        CachedMaterial = FindMaterial(TEXT("/Game"), Keywords);
        if (!CachedMaterial.IsValid())
        {
            CachedMaterial = LoadMetalMaterial();
        }
        return CachedMaterial.Get();
    }


    UMaterialInterface* LoadWoodMaterial()
    {
        static TWeakObjectPtr<UMaterialInterface> CachedMaterial;
        if (CachedMaterial.IsValid())
        {
            return CachedMaterial.Get();
        }

        const TArray<FString> Keywords =
        {
            TEXT("wood"), TEXT("timber"), TEXT("oak"), TEXT("plank")
        };
        CachedMaterial = FindMaterial(TEXT("/Game"), Keywords);
        if (!CachedMaterial.IsValid())
        {
            CachedMaterial = LoadRockMaterial();
        }

        if (CachedMaterial.IsValid())
        {
            UE_LOG(LogTemp, Log, TEXT("FloatingIslandMeshBuilder: selected windmill wood material %s."),
                *CachedMaterial->GetPathName());
        }

        return CachedMaterial.Get();
    }


    UMaterialInterface* LoadRedMaterial()
    {
        static TWeakObjectPtr<UMaterialInterface> CachedMaterial;
        if (CachedMaterial.IsValid())
        {
            return CachedMaterial.Get();
        }

        const TArray<FString> Keywords =
        {
            TEXT("red"), TEXT("rubber"), TEXT("plastic"), TEXT("orange"), TEXT("paint")
        };
        const TArray<FString> ExcludedKeywords =
        {
            TEXT("wood"), TEXT("timber"), TEXT("function"), TEXT("master")
        };

        CachedMaterial = FindMaterial(TEXT("/Game"), Keywords, ExcludedKeywords);
        if (!CachedMaterial.IsValid())
        {
            CachedMaterial = LoadGoldMaterial();
        }

        if (CachedMaterial.IsValid())
        {
            UE_LOG(LogTemp, Log, TEXT("FloatingIslandMeshBuilder: selected spring pad material %s."),
                *CachedMaterial->GetPathName());
        }

        return CachedMaterial.Get();
    }

}

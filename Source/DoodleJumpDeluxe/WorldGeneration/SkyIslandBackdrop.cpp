#include "SkyIslandBackdrop.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    struct FIslandPlacement
    {
        FVector Center;
        float TopWidth;
        float Yaw;
    };

    float GetHorizontalMeshWidth(const FBoxSphereBounds& Bounds)
    {
        return FMath::Max(Bounds.BoxExtent.X, Bounds.BoxExtent.Y) * 2.0f;
    }

    FVector GetScaledRotatedTopOffset(const FBoxSphereBounds& Bounds, float Scale, const FRotator& Rotation)
    {
        const FVector LocalTop(Bounds.Origin.X, Bounds.Origin.Y, Bounds.Origin.Z + Bounds.BoxExtent.Z);
        return Rotation.RotateVector(LocalTop * Scale);
    }
}

ASkyIslandBackdrop::ASkyIslandBackdrop()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.1f;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SceneRoot->SetMobility(EComponentMobility::Movable);
    SetRootComponent(SceneRoot);

    IslandTopInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("IslandTopInstances"));
    IslandTopInstances->SetupAttachment(SceneRoot);
    IslandTopInstances->SetMobility(EComponentMobility::Movable);
    IslandTopInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    IslandTopInstances->SetGenerateOverlapEvents(false);
    IslandTopInstances->SetCanEverAffectNavigation(false);
    IslandTopInstances->SetCastShadow(true);

    IslandRockInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("IslandRockInstances"));
    IslandRockInstances->SetupAttachment(SceneRoot);
    IslandRockInstances->SetMobility(EComponentMobility::Movable);
    IslandRockInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    IslandRockInstances->SetGenerateOverlapEvents(false);
    IslandRockInstances->SetCanEverAffectNavigation(false);
    IslandRockInstances->SetCastShadow(true);

    DistantMountainInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("DistantMountainInstances"));
    DistantMountainInstances->SetupAttachment(SceneRoot);
    DistantMountainInstances->SetMobility(EComponentMobility::Movable);
    DistantMountainInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DistantMountainInstances->SetGenerateOverlapEvents(false);
    DistantMountainInstances->SetCanEverAffectNavigation(false);
    DistantMountainInstances->SetCastShadow(true);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> PlateauAsset(
        TEXT("/Game/Iceland_Environment/Static_Meshes/SM_Iceland_Plateus_01.SM_Iceland_Plateus_01"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> ErodedRockAsset(
        TEXT("/Game/Iceland_Environment/Static_Meshes/SM_Iceland_Eroded_Mountain.SM_Iceland_Eroded_Mountain"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> DistantMountainAsset(
        TEXT("/Game/Iceland_Environment/Static_Meshes/SM_Iceland_Mountain_02.SM_Iceland_Mountain_02"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> GrassMaterial(
        TEXT("/Game/GrassMat/Materials/IM_GrassMat_Inst1.IM_GrassMat_Inst1"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultCloudMaterial(
        TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst"));

    if (PlateauAsset.Succeeded())
    {
        IslandTopInstances->SetStaticMesh(PlateauAsset.Object);
        if (GrassMaterial.Succeeded())
        {
            // GrassMat is used only on the large decorative island tops,
            // never on the small gameplay tiles.
            IslandTopInstances->SetMaterial(0, GrassMaterial.Object);
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("SkyIslandBackdrop: Iceland plateau mesh not found; decorative island tops are skipped."));
    }

    if (ErodedRockAsset.Succeeded())
    {
        IslandRockInstances->SetStaticMesh(ErodedRockAsset.Object);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("SkyIslandBackdrop: eroded mountain mesh not found; decorative rock undersides are skipped."));
    }

    if (DistantMountainAsset.Succeeded())
    {
        DistantMountainInstances->SetStaticMesh(DistantMountainAsset.Object);
    }

    if (DefaultCloudMaterial.Succeeded())
    {
        CloudVolumeMaterial = DefaultCloudMaterial.Object;
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("SkyIslandBackdrop: Unreal Engine default volumetric cloud material was not found."));
    }
}

void ASkyIslandBackdrop::BeginPlay()
{
    Super::BeginPlay();

    BaseLocation = GetActorLocation();
    BuildAtmosphere();
    BuildIslandInstances();

    if (APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
    {
        if (APawn* Player = PlayerController->GetPawn())
        {
            FollowPawn = Player;
            InitialPlayerLocation = Player->GetActorLocation();
        }
    }
}

void ASkyIslandBackdrop::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!FollowPawn.IsValid())
    {
        if (APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
        {
            if (APawn* Player = PlayerController->GetPawn())
            {
                FollowPawn = Player;
                InitialPlayerLocation = Player->GetActorLocation();
            }
        }
    }

    if (!FollowPawn.IsValid())
    {
        return;
    }

    const FVector PlayerDelta = FollowPawn->GetActorLocation() - InitialPlayerLocation;

    // The scenery follows vertical camera progress but moves only slightly
    // with horizontal player motion, producing a stable distant parallax layer.
    const FVector FollowLocation = BaseLocation + FVector(PlayerDelta.X * 0.18f, 0.0f, PlayerDelta.Z);
    SetActorLocation(FollowLocation);
}

void ASkyIslandBackdrop::BuildAtmosphere()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    bool bHasSkyAtmosphere = false;
    for (TActorIterator<ASkyAtmosphere> It(World); It; ++It)
    {
        bHasSkyAtmosphere = true;
        break;
    }
    if (!bHasSkyAtmosphere)
    {
        World->SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParameters);
    }

    ADirectionalLight* SunLight = nullptr;
    bool bHasAtmosphereSun = false;
    for (TActorIterator<ADirectionalLight> It(World); It; ++It)
    {
        ADirectionalLight* Candidate = *It;
        if (!SunLight)
        {
            SunLight = Candidate;
        }
        if (Candidate->GetComponent() && Candidate->GetComponent()->bAtmosphereSunLight)
        {
            bHasAtmosphereSun = true;
        }
    }

    if (!SunLight)
    {
        SunLight = World->SpawnActor<ADirectionalLight>(
            FVector::ZeroVector, FRotator(-42.0f, -32.0f, 0.0f), SpawnParameters);

        if (SunLight && SunLight->GetComponent())
        {
            SunLight->GetComponent()->SetIntensity(100000.0f);
            SunLight->GetComponent()->SetLightColor(FLinearColor(1.0f, 0.91f, 0.79f));
            SunLight->GetComponent()->SetAtmosphereSunLight(true);
            SunLight->GetComponent()->SetAtmosphereSunLightIndex(0);
            SunLight->GetComponent()->bCastCloudShadows = true;
            SunLight->GetComponent()->bCastShadowsOnClouds = true;
            SunLight->GetComponent()->bCastShadowsOnAtmosphere = true;
            SunLight->GetComponent()->SetMobility(EComponentMobility::Movable);
        }
    }
    else if (!bHasAtmosphereSun && SunLight->GetComponent())
    {
        // Preserve the level's existing light direction and intensity.
        SunLight->GetComponent()->SetAtmosphereSunLight(true);
        SunLight->GetComponent()->SetAtmosphereSunLightIndex(0);
    }

    bool bCreatedCloud = false;
    AVolumetricCloud* CloudActor = nullptr;
    for (TActorIterator<AVolumetricCloud> It(World); It; ++It)
    {
        CloudActor = *It;
        break;
    }
    if (!CloudActor)
    {
        CloudActor = World->SpawnActor<AVolumetricCloud>(
            FVector::ZeroVector, FRotator::ZeroRotator, SpawnParameters);
        bCreatedCloud = CloudActor != nullptr;
    }

    if (CloudActor)
    {
        UVolumetricCloudComponent* CloudComponent =
            Cast<UVolumetricCloudComponent>(CloudActor->GetComponentByClass(UVolumetricCloudComponent::StaticClass()));

        if (CloudComponent)
        {
            if (!CloudComponent->GetMaterial() && CloudVolumeMaterial)
            {
                CloudComponent->SetMaterial(CloudVolumeMaterial);
            }

            if (bCreatedCloud)
            {
                CloudComponent->SetLayerBottomAltitude(0.65f);
                CloudComponent->SetLayerHeight(2.4f);
                CloudComponent->SetViewSampleCountScale(0.8f);
                CloudComponent->SetShadowViewSampleCountScale(0.45f);
                CloudComponent->SetVisibleInRealTimeSkyCaptures(true);
            }
        }
    }

    bool bCreatedSkyLight = false;
    ASkyLight* SkyLight = nullptr;
    for (TActorIterator<ASkyLight> It(World); It; ++It)
    {
        SkyLight = *It;
        break;
    }
    if (!SkyLight)
    {
        SkyLight = World->SpawnActor<ASkyLight>(
            FVector::ZeroVector, FRotator::ZeroRotator, SpawnParameters);
        bCreatedSkyLight = SkyLight != nullptr;
    }
    if (bCreatedSkyLight && SkyLight && SkyLight->GetLightComponent())
    {
        SkyLight->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        SkyLight->GetLightComponent()->SetIntensity(1.15f);
        SkyLight->GetLightComponent()->SetRealTimeCapture(true);
        SkyLight->GetLightComponent()->bLowerHemisphereIsBlack = true;
    }

    bool bCreatedFog = false;
    AExponentialHeightFog* HeightFog = nullptr;
    for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
    {
        HeightFog = *It;
        break;
    }
    if (!HeightFog)
    {
        HeightFog = World->SpawnActor<AExponentialHeightFog>(
            BaseLocation, FRotator::ZeroRotator, SpawnParameters);
        bCreatedFog = HeightFog != nullptr;
    }
    if (bCreatedFog && HeightFog && HeightFog->GetComponent())
    {
        UExponentialHeightFogComponent* Fog = HeightFog->GetComponent();
        Fog->SetFogDensity(0.0065f);
        Fog->SetFogHeightFalloff(0.13f);
        Fog->SetFogInscatteringColor(FLinearColor(0.48f, 0.65f, 0.84f));
        Fog->SetDirectionalInscatteringColor(FLinearColor(0.83f, 0.90f, 1.0f));
        Fog->SetFogMaxOpacity(0.72f);
        Fog->bEnableVolumetricFog = false;
    }
}

void ASkyIslandBackdrop::BuildIslandInstances()
{
    const UStaticMesh* PlateauMesh = IslandTopInstances ? IslandTopInstances->GetStaticMesh() : nullptr;
    const UStaticMesh* RockMesh = IslandRockInstances ? IslandRockInstances->GetStaticMesh() : nullptr;
    const UStaticMesh* MountainMesh = DistantMountainInstances ? DistantMountainInstances->GetStaticMesh() : nullptr;

    const TArray<FIslandPlacement> Islands =
    {
        { FVector(-2550.0f, -2500.0f, -1450.0f), 2500.0f, 18.0f },
        { FVector(2350.0f, -3300.0f, -250.0f), 3150.0f, 224.0f },
        { FVector(-2050.0f, -4400.0f, 1050.0f), 2350.0f, 316.0f },
        { FVector(3050.0f, -5400.0f, 2050.0f), 3500.0f, 82.0f },
        { FVector(-3200.0f, -6700.0f, 3650.0f), 2900.0f, 154.0f },
        { FVector(1500.0f, -7900.0f, 5150.0f), 3900.0f, 248.0f },
        { FVector(-700.0f, -9300.0f, 6800.0f), 3200.0f, 44.0f }
    };

    if (PlateauMesh)
    {
        const FBoxSphereBounds Bounds = PlateauMesh->GetBounds();
        const float SourceWidth = GetHorizontalMeshWidth(Bounds);

        if (SourceWidth > KINDA_SMALL_NUMBER)
        {
            for (const FIslandPlacement& Island : Islands)
            {
                const float Scale = Island.TopWidth / SourceWidth;
                const FRotator Rotation(0.0f, Island.Yaw, 0.0f);
                const FVector Location = Island.Center - GetScaledRotatedTopOffset(Bounds, Scale, Rotation);
                IslandTopInstances->AddInstance(FTransform(Rotation, Location, FVector(Scale)));
            }
        }
    }

    if (RockMesh && PlateauMesh)
    {
        const FBoxSphereBounds RockBounds = RockMesh->GetBounds();
        const float SourceWidth = GetHorizontalMeshWidth(RockBounds);

        if (SourceWidth > KINDA_SMALL_NUMBER)
        {
            for (const FIslandPlacement& Island : Islands)
            {
                const float Scale = (Island.TopWidth * 1.12f) / SourceWidth;
                const FRotator Rotation(0.0f, Island.Yaw, 0.0f);
                const FVector RockTopOffset = GetScaledRotatedTopOffset(RockBounds, Scale, Rotation);
                const FVector RockLocation = Island.Center + FVector(0.0f, 0.0f, -90.0f) - RockTopOffset;
                IslandRockInstances->AddInstance(FTransform(Rotation, RockLocation, FVector(Scale)));
            }
        }
    }

    if (MountainMesh)
    {
        const FBoxSphereBounds Bounds = MountainMesh->GetBounds();
        const float SourceWidth = GetHorizontalMeshWidth(Bounds);

        if (SourceWidth > KINDA_SMALL_NUMBER)
        {
            const TArray<FIslandPlacement> DistantRanges =
            {
                { FVector(-6100.0f, -11200.0f, -1250.0f), 9000.0f, 12.0f },
                { FVector(5600.0f, -13700.0f, 1050.0f), 10500.0f, 192.0f },
                { FVector(-500.0f, -16500.0f, 3700.0f), 12500.0f, 275.0f }
            };

            for (const FIslandPlacement& Range : DistantRanges)
            {
                const float Scale = Range.TopWidth / SourceWidth;
                const FRotator Rotation(0.0f, Range.Yaw, 0.0f);
                const FVector Location = Range.Center - Rotation.RotateVector(Bounds.Origin * Scale);
                DistantMountainInstances->AddInstance(FTransform(Rotation, Location, FVector(Scale)));
            }
        }
    }
}

#include "SkyIslandBackdrop.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FloatingIslandMeshBuilder.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ASkyIslandBackdrop::ASkyIslandBackdrop()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.1f;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SceneRoot->SetMobility(EComponentMobility::Movable);
    SetRootComponent(SceneRoot);

    TowerCylinderInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("TowerCylinderInstances"));
    TowerCylinderInstances->SetupAttachment(SceneRoot);
    TowerCylinderInstances->SetMobility(EComponentMobility::Movable);
    TowerCylinderInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TowerCylinderInstances->SetGenerateOverlapEvents(false);
    TowerCylinderInstances->SetCanEverAffectNavigation(false);
    TowerCylinderInstances->SetCastShadow(true);

    TowerBlockInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("TowerBlockInstances"));
    TowerBlockInstances->SetupAttachment(SceneRoot);
    TowerBlockInstances->SetMobility(EComponentMobility::Movable);
    TowerBlockInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TowerBlockInstances->SetGenerateOverlapEvents(false);
    TowerBlockInstances->SetCanEverAffectNavigation(false);
    TowerBlockInstances->SetCastShadow(true);

    WindmillBladeInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("WindmillBladeInstances"));
    WindmillBladeInstances->SetupAttachment(SceneRoot);
    WindmillBladeInstances->SetMobility(EComponentMobility::Movable);
    WindmillBladeInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WindmillBladeInstances->SetGenerateOverlapEvents(false);
    WindmillBladeInstances->SetCanEverAffectNavigation(false);
    WindmillBladeInstances->SetCastShadow(true);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(
        TEXT("/Engine/BasicShapes/Cube.Cube"));

    if (CylinderMesh.Succeeded())
    {
        TowerCylinderInstances->SetStaticMesh(CylinderMesh.Object);
    }
    if (CubeMesh.Succeeded())
    {
        TowerBlockInstances->SetStaticMesh(CubeMesh.Object);
        WindmillBladeInstances->SetStaticMesh(CubeMesh.Object);
    }

    static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultCloudMaterial(
        TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst"));
    if (DefaultCloudMaterial.Succeeded())
    {
        CloudVolumeMaterial = DefaultCloudMaterial.Object;
    }
}

void ASkyIslandBackdrop::BeginPlay()
{
    Super::BeginPlay();

    BaseLocation = GetActorLocation();
    RockMaterial = FloatingIslandMeshBuilder::LoadRockMaterial();
    GrassMaterial = FloatingIslandMeshBuilder::LoadGrassMaterial();

    if (RockMaterial)
    {
        TowerCylinderInstances->SetMaterial(0, RockMaterial);
        TowerBlockInstances->SetMaterial(0, RockMaterial);
        WindmillBladeInstances->SetMaterial(0, RockMaterial);
    }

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

    // Distant scenery moves slower than the player: this gives visible depth
    // and parallax instead of pinning every tower to the camera.
    const FVector FollowLocation = BaseLocation + FVector(PlayerDelta.X * 0.16f, 0.0f, PlayerDelta.Z * 0.34f);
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
    DecorativeIslandMeshes.Reset();

    // The background is composed as a fantasy ruin skyline, not as a row of
    // giant mountain meshes. Islands sit behind the playable route and use
    // the same layered rock/grass material treatment as the small platforms.
    AddDecorativeIsland(FVector(-1850.0f, -2450.0f, -350.0f), 540.0f, 360.0f, 250.0f, 1101, 190);
    AddDecorativeIsland(FVector(1650.0f, -3300.0f, 520.0f), 660.0f, 410.0f, 310.0f, 1102, 220);
    AddDecorativeIsland(FVector(-2550.0f, -5400.0f, 2050.0f), 760.0f, 500.0f, 360.0f, 1103, 240);
    AddDecorativeIsland(FVector(2500.0f, -6700.0f, 3450.0f), 850.0f, 540.0f, 390.0f, 1104, 270);
    AddDecorativeIsland(FVector(-900.0f, -9300.0f, 5150.0f), 1040.0f, 650.0f, 460.0f, 1105, 310);
    AddDecorativeIsland(FVector(3300.0f, -11800.0f, 6900.0f), 920.0f, 590.0f, 420.0f, 1106, 280);

    // Ancient stone towers form the recognizable background silhouette.
    AddTower(FVector(1450.0f, -4100.0f, 230.0f), 1750.0f, 185.0f, true);
    AddTower(FVector(-1950.0f, -6900.0f, 1760.0f), 2120.0f, 170.0f, false);
    AddTower(FVector(2850.0f, -8750.0f, 3150.0f), 2580.0f, 220.0f, true);
    AddTower(FVector(-3450.0f, -10500.0f, 4400.0f), 1860.0f, 155.0f, false);
    AddTower(FVector(900.0f, -13900.0f, 6300.0f), 2950.0f, 245.0f, true);
}

void ASkyIslandBackdrop::AddDecorativeIsland(const FVector& Location,
    float RadiusX, float RadiusY, float Depth, int32 Seed, int32 GrassBladeCount)
{
    UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(
        this, MakeUniqueObjectName(this, UProceduralMeshComponent::StaticClass(), TEXT("DistantFloatingIsland")));

    if (!Mesh)
    {
        return;
    }

    Mesh->SetupAttachment(SceneRoot);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetRelativeLocation(Location);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCastShadow(true);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->RegisterComponent();

    FFloatingIslandMeshData Data;
    FloatingIslandMeshBuilder::Build(RadiusX, RadiusY, Depth, Seed, GrassBladeCount, Data);
    FloatingIslandMeshBuilder::Apply(Mesh, Data, RockMaterial, GrassMaterial);
    DecorativeIslandMeshes.Add(Mesh);
}

void ASkyIslandBackdrop::AddTower(const FVector& Location, float Height,
    float Radius, bool bAddWindmill)
{
    if (!TowerCylinderInstances || !TowerBlockInstances)
    {
        return;
    }

    // Basic cylinder is 100 cm high and 100 cm wide. Repeated stone courses
    // create a tapered medieval tower with projecting belts and a broken top.
    auto AddCylinder = [this](const FVector& Center, float R, float H)
    {
        const FVector Scale(R / 50.0f, R / 50.0f, H / 100.0f);
        TowerCylinderInstances->AddInstance(FTransform(FRotator::ZeroRotator, Center, Scale));
    };

    auto AddBlock = [this](const FVector& Center, const FRotator& Rotation, const FVector& Scale)
    {
        TowerBlockInstances->AddInstance(FTransform(Rotation, Center, Scale));
    };

    AddCylinder(Location + FVector(0.0f, 0.0f, 24.0f), Radius * 1.48f, 48.0f);
    AddCylinder(Location + FVector(0.0f, 0.0f, Height * 0.52f), Radius * 0.84f, Height);
    AddCylinder(Location + FVector(0.0f, 0.0f, Height * 0.22f), Radius * 1.08f, 34.0f);
    AddCylinder(Location + FVector(0.0f, 0.0f, Height * 0.48f), Radius * 1.05f, 27.0f);
    AddCylinder(Location + FVector(0.0f, 0.0f, Height * 0.74f), Radius * 1.07f, 30.0f);
    AddCylinder(Location + FVector(0.0f, 0.0f, Height), Radius * 1.22f, 42.0f);

    // Broken battlements; each tower gets a slightly different count/spacing.
    const int32 BattlementCount = 8;
    for (int32 Index = 0; Index < BattlementCount; ++Index)
    {
        const float Angle = 2.0f * PI * Index / BattlementCount;
        const FVector Offset(FMath::Cos(Angle) * Radius * 1.04f,
            FMath::Sin(Angle) * Radius * 1.04f, Height + 42.0f);
        const float BlockHeight = (Index % 3 == 0) ? 0.95f : 0.65f;
        AddBlock(Location + Offset, FRotator(0.0f, FMath::RadiansToDegrees(Angle), 0.0f),
            FVector(0.34f, 0.34f, BlockHeight));
    }

    if (bAddWindmill)
    {
        const FVector Hub = Location + FVector(0.0f, Radius * 1.12f, Height * 0.78f);
        const float BladeLength = Radius * 1.65f;

        // Four timber-like blades on the camera-facing side of the tower.
        for (int32 Blade = 0; Blade < 4; ++Blade)
        {
            const float Pitch = 45.0f + Blade * 90.0f;
            const FRotator BladeRotation(Pitch, 0.0f, 0.0f);
            const FVector BladeOffset(
                FMath::Cos(FMath::DegreesToRadians(Pitch)) * BladeLength * 0.52f,
                0.0f,
                FMath::Sin(FMath::DegreesToRadians(Pitch)) * BladeLength * 0.52f);

            WindmillBladeInstances->AddInstance(FTransform(BladeRotation,
                Hub + BladeOffset, FVector(1.15f, 0.11f, 0.22f)));
        }

        AddCylinder(Hub, Radius * 0.18f, Radius * 0.16f);
    }
}

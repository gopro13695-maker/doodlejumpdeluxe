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
    }

    // Windmill sails should read as timber against the stone towers.
    UMaterialInterface* WoodMaterial = FloatingIslandMeshBuilder::LoadWoodMaterial();
    if (WoodMaterial)
    {
        WindmillBladeInstances->SetMaterial(0, WoodMaterial);
    }
    else if (RockMaterial)
    {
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
            SunLight->GetComponent()->SetLightColor(FLinearColor(1.0f, 0.91f, 0.79f), false);
            SunLight->GetComponent()->SetAtmosphereSunLight(true);
            SunLight->GetComponent()->SetAtmosphereSunLightIndex(0);
            SunLight->GetComponent()->bCastCloudShadows = true;
            SunLight->GetComponent()->bCastShadowsOnClouds = true;
            SunLight->GetComponent()->bCastShadowsOnAtmosphere = true;
            SunLight->GetComponent()->SetMobility(EComponentMobility::Movable);
        }
    }
    else if (SunLight && SunLight->GetComponent())
    {
        // Preserve the authored sun direction and exposure while enabling
        // atmospheric and cloud interaction for the fantasy sky.
        UDirectionalLightComponent* Light = SunLight->GetComponent();
        if (!bHasAtmosphereSun)
        {
            Light->SetAtmosphereSunLight(true);
            Light->SetAtmosphereSunLightIndex(0);
        }
        Light->bCastCloudShadows = true;
        Light->bCastShadowsOnClouds = true;
        Light->bCastShadowsOnAtmosphere = true;
        Light->SetLightColor(FLinearColor(1.0f, 0.90f, 0.78f), false);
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
                // A broad, soft cloud bank sits below the upper play space.
                CloudComponent->SetLayerBottomAltitude(0.35f);
                CloudComponent->SetLayerHeight(2.8f);
                CloudComponent->SetViewSampleCountScale(0.95f);
                CloudComponent->SetShadowViewSampleCountScale(0.55f);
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
    AddTower(FVector(-2200.0f, -5100.0f, 1050.0f), 1420.0f, 138.0f, false);
    AddTower(FVector(-1950.0f, -6900.0f, 1760.0f), 2120.0f, 170.0f, false);
    AddTower(FVector(2850.0f, -8750.0f, 3150.0f), 2580.0f, 220.0f, true);
    AddTower(FVector(-3450.0f, -10500.0f, 4400.0f), 1860.0f, 155.0f, false);
    AddTower(FVector(900.0f, -13900.0f, 6300.0f), 2950.0f, 245.0f, true);
    AddTower(FVector(3600.0f, -16100.0f, 7600.0f), 2050.0f, 180.0f, false);
    AddTower(FVector(-1450.0f, -18400.0f, 9800.0f), 2750.0f, 220.0f, true);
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

    auto AddCylinder = [this](const FVector& Center, float R, float H)
    {
        const FVector Scale(R / 50.0f, R / 50.0f, H / 100.0f);
        TowerCylinderInstances->AddInstance(FTransform(FRotator::ZeroRotator, Center, Scale));
    };

    auto AddBlock = [this](const FVector& Center, const FRotator& Rotation, const FVector& Scale)
    {
        TowerBlockInstances->AddInstance(FTransform(Rotation, Center, Scale));
    };

    // Narrow stone core sits behind hand-laid courses. It keeps the tower
    // visually solid while the larger outer blocks break up the smooth shape.
    AddCylinder(Location + FVector(0.0f, 0.0f, Height * 0.50f), Radius * 0.66f, Height);
    AddCylinder(Location + FVector(0.0f, 0.0f, 18.0f), Radius * 1.18f, 42.0f);

    const int32 CourseCount = FMath::Clamp(FMath::RoundToInt(Height / 165.0f), 8, 16);
    const int32 BlocksPerCourse = 12;
    const float CourseHeight = Height / static_cast<float>(CourseCount);
    const float WallDepth = Radius * 0.30f;
    FRandomStream MasonryRandom(FMath::FloorToInt(Location.X * 0.37f + Location.Y * 0.13f + Height));

    // Individual stone blocks, staggered from course to course, create the
    // layered medieval masonry visible in the reference instead of a bare tube.
    for (int32 Course = 0; Course < CourseCount; ++Course)
    {
        const float CourseFraction = (static_cast<float>(Course) + 0.5f) / CourseCount;
        const float WallRadius = Radius * (0.82f - 0.045f * CourseFraction);
        const float CourseZ = (static_cast<float>(Course) + 0.5f) * CourseHeight;
        const float CourseOffset = (Course % 2 == 0) ? 0.0f : PI / BlocksPerCourse;

        for (int32 Block = 0; Block < BlocksPerCourse; ++Block)
        {
            const float Angle = 2.0f * PI * Block / BlocksPerCourse + CourseOffset;
            const float Jitter = MasonryRandom.FRandRange(-2.0f, 2.0f);
            const float TangentialWidth = (2.0f * PI * WallRadius / BlocksPerCourse)
                * MasonryRandom.FRandRange(0.84f, 0.94f);
            const float BlockHeight = CourseHeight * MasonryRandom.FRandRange(0.68f, 0.82f);
            const float RadialCenter = WallRadius + WallDepth * 0.08f;
            const FVector Center = Location + FVector(
                FMath::Cos(Angle) * RadialCenter,
                FMath::Sin(Angle) * RadialCenter,
                CourseZ + Jitter);

            const FRotator Rotation(0.0f,
                FMath::RadiansToDegrees(Angle) + 90.0f, 0.0f);
            AddBlock(Center, Rotation,
                FVector(TangentialWidth / 100.0f, WallDepth / 100.0f, BlockHeight / 100.0f));
        }
    }

    // Projecting circular belts and balconies give each tower readable tiers.
    const float LedgeLevels[] = { 0.22f, 0.48f, 0.74f, 1.0f };
    for (float Level : LedgeLevels)
    {
        const float LedgeRadius = Radius * (Level > 0.95f ? 1.08f : 1.01f);
        const float LedgeHeight = Level > 0.95f ? 48.0f : 26.0f;
        AddCylinder(Location + FVector(0.0f, 0.0f, Height * Level),
            LedgeRadius, LedgeHeight);
    }

    // Broken battlements sit above the top coping; their spacing is deliberately
    // imperfect so the skyline feels like old ruins rather than a smooth kit.
    const int32 BattlementCount = 10;
    for (int32 Index = 0; Index < BattlementCount; ++Index)
    {
        const float Angle = 2.0f * PI * Index / BattlementCount;
        const float BlockHeight = (Index % 3 == 0) ? 0.92f : 0.68f;
        const float BattlementRadius = Radius * 1.02f;
        const float Width = (2.0f * PI * BattlementRadius / BattlementCount) * 0.72f;
        const FVector Offset(
            FMath::Cos(Angle) * BattlementRadius,
            FMath::Sin(Angle) * BattlementRadius,
            Height + 28.0f + BlockHeight * 36.0f);
        AddBlock(Location + Offset,
            FRotator(0.0f, FMath::RadiansToDegrees(Angle) + 90.0f, 0.0f),
            FVector(Width / 100.0f, Radius * 0.30f / 100.0f, BlockHeight));
    }

    if (bAddWindmill && WindmillBladeInstances)
    {
        const FVector Hub = Location + FVector(0.0f, Radius * 1.10f, Height * 0.78f);
        const float BladeLength = Radius * 1.72f;

        // Timber arms and broad sail panels are separate shapes. This makes
        // the windmill silhouette legible even when seen from far away.
        for (int32 Blade = 0; Blade < 4; ++Blade)
        {
            const float Pitch = 45.0f + Blade * 90.0f;
            const FRotator BladeRotation(Pitch, 0.0f, 0.0f);
            const FVector Direction = BladeRotation.RotateVector(FVector::ForwardVector);
            const FVector SailCenter = Hub + Direction * BladeLength * 0.58f;

            WindmillBladeInstances->AddInstance(FTransform(
                BladeRotation, Hub + Direction * (BladeLength * 0.50f),
                FVector(BladeLength / 100.0f, 0.075f, 0.10f)));
            WindmillBladeInstances->AddInstance(FTransform(
                BladeRotation, SailCenter,
                FVector(BladeLength * 0.38f / 100.0f, 0.055f, BladeLength * 0.16f / 100.0f)));
        }

        TowerCylinderInstances->AddInstance(FTransform(FRotator(0.0f, 0.0f, 90.0f),
            Hub, FVector(Radius * 0.18f / 50.0f, Radius * 0.18f / 50.0f, Radius * 0.18f / 50.0f)));
    }
}

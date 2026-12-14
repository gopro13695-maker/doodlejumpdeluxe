#include "SkyIslandBackdrop.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/SceneComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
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
    TowerCylinderInstances->SetCastShadow(false);

    TowerBlockInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("TowerBlockInstances"));
    TowerBlockInstances->SetupAttachment(SceneRoot);
    TowerBlockInstances->SetMobility(EComponentMobility::Movable);
    TowerBlockInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TowerBlockInstances->SetGenerateOverlapEvents(false);
    TowerBlockInstances->SetCanEverAffectNavigation(false);
    TowerBlockInstances->SetCastShadow(false);

    WindmillBladeInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("WindmillBladeInstances"));
    WindmillBladeInstances->SetupAttachment(SceneRoot);
    WindmillBladeInstances->SetMobility(EComponentMobility::Movable);
    WindmillBladeInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WindmillBladeInstances->SetGenerateOverlapEvents(false);
    WindmillBladeInstances->SetCanEverAffectNavigation(false);
    WindmillBladeInstances->SetCastShadow(false);

    NaturalMountainInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("NaturalMountainInstances"));
    NaturalMountainInstances->SetupAttachment(SceneRoot);
    NaturalMountainInstances->SetMobility(EComponentMobility::Movable);
    NaturalMountainInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    NaturalMountainInstances->SetGenerateOverlapEvents(false);
    NaturalMountainInstances->SetCanEverAffectNavigation(false);
    NaturalMountainInstances->SetCastShadow(false);

    CrestInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("CrestInstances"));
    CrestInstances->SetupAttachment(SceneRoot);
    CrestInstances->SetMobility(EComponentMobility::Movable);
    CrestInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CrestInstances->SetGenerateOverlapEvents(false);
    CrestInstances->SetCanEverAffectNavigation(false);
    CrestInstances->SetCastShadow(false);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(
        TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> IcelandMountainMesh(
        TEXT("/Game/Iceland_Environment/Static_Meshes/SM_Iceland_Mountain_02.SM_Iceland_Mountain_02"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> IcelandCrestMesh(
        TEXT("/Game/Iceland_Environment/Static_Meshes/SM_Iceland_Crest.SM_Iceland_Crest"));

    if (CylinderMesh.Succeeded())
    {
        TowerCylinderInstances->SetStaticMesh(CylinderMesh.Object);
    }
    if (CubeMesh.Succeeded())
    {
        TowerBlockInstances->SetStaticMesh(CubeMesh.Object);
        WindmillBladeInstances->SetStaticMesh(CubeMesh.Object);
    }
    if (IcelandMountainMesh.Succeeded())
    {
        NaturalMountainInstances->SetStaticMesh(IcelandMountainMesh.Object);
    }
    if (IcelandCrestMesh.Succeeded())
    {
        CrestInstances->SetStaticMesh(IcelandCrestMesh.Object);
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

    UMaterialInterface* TowerStoneMaterial = RockMaterial;
    UStaticMesh* TowerStoneMesh = Cast<UStaticMesh>(StaticLoadObject(
        UStaticMesh::StaticClass(), nullptr,
        TEXT("/Game/Iceland_Environment/Static_Meshes/SM_Iceland_Mountain_02.SM_Iceland_Mountain_02")));
    if (TowerStoneMesh && TowerStoneMesh->GetStaticMaterials().Num() > 0)
    {
        TowerStoneMaterial = TowerStoneMesh->GetMaterial(0);
    }

    if (TowerStoneMaterial)
    {
        TowerCylinderInstances->SetMaterial(0, TowerStoneMaterial);
        TowerBlockInstances->SetMaterial(0, TowerStoneMaterial);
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
    const FVector FollowLocation = BaseLocation + FVector(PlayerDelta.X * 0.08f, 0.0f, PlayerDelta.Z * 0.18f);
    SetActorLocation(FollowLocation);
}

void ASkyIslandBackdrop::BuildAtmosphere()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    // Hide the starter map's checkerboard floor regardless of whether it
    // is a StaticMeshActor or a Landscape/Blueprint actor. Only broad, nearly
    // flat geometry below the start is considered; the floating islands and
    // tower silhouettes are deliberately left untouched.
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        AActor* Candidate = *It;
        if (!Candidate || Candidate == this)
        {
            continue;
        }

        FString ActorName = Candidate->GetName();
        ActorName.ToLowerInline();
        const bool bNamedAsGround =
            ActorName.Contains(TEXT("floor")) ||
            ActorName.Contains(TEXT("ground")) ||
            ActorName.Contains(TEXT("landscape")) ||
            ActorName.Contains(TEXT("plane"));

        TArray<UPrimitiveComponent*> PrimitiveComponents;
        Candidate->GetComponents<UPrimitiveComponent>(PrimitiveComponents);

        bool bHideGroundActor = false;
        for (UPrimitiveComponent* Primitive : PrimitiveComponents)
        {
            if (!Primitive || !Primitive->IsRegistered())
            {
                continue;
            }

            const FBoxSphereBounds Bounds = Primitive->Bounds;
            const bool bBroadFlatSurface =
                Bounds.BoxExtent.X > 1300.0f &&
                Bounds.BoxExtent.Y > 1300.0f &&
                Bounds.BoxExtent.Z < 220.0f;
            const bool bLargeNamedSurface =
                bNamedAsGround &&
                Bounds.BoxExtent.X > 500.0f &&
                Bounds.BoxExtent.Y > 500.0f &&
                Bounds.BoxExtent.Z < 520.0f;
            const bool bLargeLandscapeActor =
            ActorName.Contains(TEXT("landscape")) &&
            Bounds.BoxExtent.X > 500.0f &&
            Bounds.BoxExtent.Y > 500.0f;
            const bool bBelowStart = Bounds.Origin.Z < BaseLocation.Z + 2500.0f;

            if (bBelowStart && (bBroadFlatSurface || bLargeNamedSurface || bLargeLandscapeActor))
            {
                bHideGroundActor = true;
                break;
            }
        }

        if (bHideGroundActor)
        {
            Candidate->SetActorHiddenInGame(true);
            Candidate->SetActorEnableCollision(false);
            UE_LOG(LogTemp, Log, TEXT("SkyIslandBackdrop: hid template ground actor %s."),
                *Candidate->GetName());
        }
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
            SunLight->GetComponent()->SetIntensity(78000.0f);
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
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensity(78000.0f);
        Light->SetLightColor(FLinearColor(1.0f, 0.88f, 0.72f), false);
        Light->bCastCloudShadows = true;
        Light->bCastShadowsOnClouds = true;
        Light->bCastShadowsOnAtmosphere = true;
        SunLight->SetActorRotation(FRotator(-36.0f, -42.0f, 0.0f));
    }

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
    }

    if (CloudActor)
    {
        UVolumetricCloudComponent* CloudComponent =
            Cast<UVolumetricCloudComponent>(CloudActor->GetComponentByClass(UVolumetricCloudComponent::StaticClass()));

        if (CloudComponent)
        {
            // Always apply the engine's soft volumetric-cloud material and
            // settings, including when the level already had a cloud actor.
            if (CloudVolumeMaterial)
            {
                CloudComponent->SetMaterial(CloudVolumeMaterial);
            }

            // Cloud base at 25 m, with a broad layer above the route.
            // Distances are in kilometres, as required by UVolumetricCloudComponent.
            CloudComponent->SetLayerBottomAltitude(0.025f);
            CloudComponent->SetLayerHeight(0.55f);
            CloudComponent->SetTracingMaxDistance(55.0f);
            CloudComponent->SetTracingStartMaxDistance(50.0f);
            CloudComponent->SetTracingStartDistanceFromCamera(0.0f);
            CloudComponent->SetGroundAlbedo(FColor(155, 170, 190));
            CloudComponent->SetSkyLightCloudBottomOcclusion(0.42f);
            CloudComponent->SetViewSampleCountScale(1.55f);
            CloudComponent->SetShadowViewSampleCountScale(0.65f);
            CloudComponent->SetVisibleInRealTimeSkyCaptures(true);
            CloudComponent->SetRenderInMainPass(true);
        }
    }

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
    }
    if (SkyLight && SkyLight->GetLightComponent())
    {
        SkyLight->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        SkyLight->GetLightComponent()->SetIntensity(1.65f);
        SkyLight->GetLightComponent()->SetRealTimeCapture(true);
        SkyLight->GetLightComponent()->bLowerHemisphereIsBlack = true;
    }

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
    }
    if (HeightFog && HeightFog->GetComponent())
    {
        UExponentialHeightFogComponent* Fog = HeightFog->GetComponent();
        Fog->SetFogDensity(0.0050f);
        Fog->SetFogHeightFalloff(0.09f);
        Fog->SetFogInscatteringColor(FLinearColor(0.56f, 0.70f, 0.94f));
        Fog->SetDirectionalInscatteringColor(FLinearColor(0.98f, 0.86f, 0.69f));
        Fog->SetFogMaxOpacity(0.86f);
        Fog->SetStartDistance(5500.0f);
        Fog->SetVolumetricFogStartDistance(5500.0f);
        Fog->SetDirectionalInscatteringStartDistance(6500.0f);
        Fog->bEnableVolumetricFog = true;
    }
}

void ASkyIslandBackdrop::BuildIslandInstances()
{
    DecorativeIslandMeshes.Reset();

    // The background is composed as a fantasy ruin skyline, not as a row of
    // giant mountain meshes. Islands sit behind the playable route and use
    // the same layered rock/grass material treatment as the small platforms.
    // A layered field of floating terrain fills the frame at several depths.
    // Large silhouettes are deliberately offset so the playable islands stay readable.
    // Only a few medium and distant scenic islands frame the playable route.
    // Keep the near field clear so the camera never confuses decoration with landing platforms.
    AddDecorativeIsland(FVector(-2100.0f, -6800.0f, -350.0f), 760.0f, 500.0f, 360.0f, 2101, 300);
    AddDecorativeIsland(FVector(2200.0f, -9200.0f, 850.0f), 850.0f, 560.0f, 420.0f, 2102, 340);
    AddDecorativeIsland(FVector(-3200.0f, -13800.0f, 2600.0f), 980.0f, 640.0f, 470.0f, 2103, 380);
    AddDecorativeIsland(FVector(3200.0f, -17800.0f, 4400.0f), 1120.0f, 720.0f, 520.0f, 2104, 420);
    AddDecorativeIsland(FVector(-1200.0f, -22200.0f, 6500.0f), 1280.0f, 820.0f, 620.0f, 2105, 480);
    AddDecorativeIsland(FVector(3900.0f, -26600.0f, 8500.0f), 1160.0f, 760.0f, 560.0f, 2106, 430);
    AddDecorativeIsland(FVector(-3550.0f, -31000.0f, 10800.0f), 1380.0f, 890.0f, 680.0f, 2107, 520);
    AddDecorativeIsland(FVector(1800.0f, -35000.0f, 13000.0f), 1500.0f, 960.0f, 740.0f, 2108, 560);

    // Five separated architectural silhouettes replace the previous wall of pillars.
    // The first tower is the readable landmark; the rest fade into the cloud distance.
    AddTower(FVector(2300.0f, -11200.0f, 1150.0f), 2650.0f, 320.0f, true);
    AddTower(FVector(-2850.0f, -16600.0f, 3550.0f), 1950.0f, 260.0f, false);
    AddTower(FVector(3500.0f, -22400.0f, 6100.0f), 2350.0f, 295.0f, true);
    AddTower(FVector(-4250.0f, -28600.0f, 8650.0f), 1850.0f, 245.0f, false);
    AddTower(FVector(500.0f, -34400.0f, 11300.0f), 2450.0f, 300.0f, true);

    // Natural Iceland peaks sit behind the designed towers. Using the actual
    // installed meshes adds irregular rock silhouettes and breaks the repeated
    // cylindrical rhythm of the procedural ruins.
    auto AddNaturalPeak = [](UHierarchicalInstancedStaticMeshComponent* Component,
        const FVector& Center, float TargetWidth, float TargetDepth, float TargetHeight,
        float Yaw)
    {
        if (!Component || !Component->GetStaticMesh())
        {
            return;
        }

        const FBoxSphereBounds Bounds = Component->GetStaticMesh()->GetBounds();
        const FVector Extent = Bounds.BoxExtent;
        if (Extent.X < KINDA_SMALL_NUMBER || Extent.Y < KINDA_SMALL_NUMBER ||
            Extent.Z < KINDA_SMALL_NUMBER)
        {
            return;
        }

        const FVector Scale(
            TargetWidth / (Extent.X * 2.0f),
            TargetDepth / (Extent.Y * 2.0f),
            TargetHeight / (Extent.Z * 2.0f));
        const FRotator Rotation(0.0f, Yaw, 0.0f);
        const FVector MeshLocation = Center - Rotation.RotateVector(Bounds.Origin * Scale);
        Component->AddInstance(FTransform(Rotation, MeshLocation, Scale));
    };

    // Natural Iceland peaks sit behind the ruins, not in the playable foreground.
    AddNaturalPeak(NaturalMountainInstances, FVector(-4700.0f, -19500.0f, 3300.0f), 1850.0f, 1550.0f, 2850.0f, 12.0f);
    AddNaturalPeak(NaturalMountainInstances, FVector(3650.0f, -24600.0f, 5900.0f), 2100.0f, 1750.0f, 3300.0f, 196.0f);
    AddNaturalPeak(NaturalMountainInstances, FVector(-4250.0f, -31500.0f, 9100.0f), 2300.0f, 1900.0f, 3650.0f, 278.0f);
    AddNaturalPeak(NaturalMountainInstances, FVector(3900.0f, -37800.0f, 12400.0f), 2450.0f, 2050.0f, 3900.0f, 88.0f);

    AddNaturalPeak(CrestInstances, FVector(-3500.0f, -18200.0f, 3000.0f), 1000.0f, 900.0f, 1850.0f, 45.0f);
    AddNaturalPeak(CrestInstances, FVector(2950.0f, -26000.0f, 6500.0f), 1150.0f, 1000.0f, 2150.0f, 128.0f);
    AddNaturalPeak(CrestInstances, FVector(4250.0f, -33500.0f, 10400.0f), 1250.0f, 1050.0f, 2350.0f, 225.0f);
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
    FloatingIslandMeshBuilder::Apply(Mesh, Data, RockMaterial,
        FloatingIslandMeshBuilder::LoadTurfMaterial(), GrassMaterial);
    // Apply() initializes mesh sections and enables shadows; turn them back
    // off afterwards for distant set dressing to keep the playable foreground crisp.
    Mesh->SetCastShadow(false);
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

    // Four attached buttresses break the silhouette into a ruined keep instead
    // of a single narrow tube. Their caps read as projecting stone supports.
    for (int32 Buttress = 0; Buttress < 4; ++Buttress)
    {
        const float Angle = PI * 0.25f + Buttress * PI * 0.5f;
        const FVector Offset(
            FMath::Cos(Angle) * Radius * 0.72f,
            FMath::Sin(Angle) * Radius * 0.72f,
            Height * 0.36f);
        AddCylinder(Location + Offset, Radius * 0.19f, Height * 0.72f);
        AddCylinder(Location + FVector(Offset.X, Offset.Y, 58.0f),
            Radius * 0.26f, 54.0f);
    }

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

    // Small upper turrets and projecting caps create a clustered castle crown.
    for (int32 Turret = 0; Turret < 3; ++Turret)
    {
        const float Angle = 2.0f * PI * Turret / 3.0f + 0.35f;
        const FVector TurretOffset(
            FMath::Cos(Angle) * Radius * 0.52f,
            FMath::Sin(Angle) * Radius * 0.52f,
            Height + 88.0f);
        AddCylinder(Location + TurretOffset, Radius * 0.17f, Height * 0.20f);
        AddCylinder(Location + TurretOffset + FVector(0.0f, 0.0f, Height * 0.12f),
            Radius * 0.23f, 34.0f);
    }

    // Broken battlements sit above the top coping; their spacing is deliberately
    // imperfect so the skyline feels like old ruins rather than a smooth kit.
    const int32 BattlementCount = 12;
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

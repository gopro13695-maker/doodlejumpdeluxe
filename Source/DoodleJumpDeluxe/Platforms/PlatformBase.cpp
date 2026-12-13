#include "PlatformBase.h"
#include "Characters/DoodleCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

APlatformBase::APlatformBase()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    PlatformMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlatformMesh"));
    PlatformMesh->SetupAttachment(SceneRoot);
    PlatformMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PlatformMesh->SetGenerateOverlapEvents(false);

    RockMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RockMesh"));
    RockMesh->SetupAttachment(SceneRoot);
    RockMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RockMesh->SetGenerateOverlapEvents(false);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> PlateauAsset(
        TEXT("/Game/Iceland_Environment/Static_Meshes/SM_Iceland_Plateus_01.SM_Iceland_Plateus_01"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> ErodedRockAsset(
        TEXT("/Game/Iceland_Environment/Static_Meshes/SM_Iceland_Eroded_Mountain.SM_Iceland_Eroded_Mountain"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> GrassMaterial(
        TEXT("/Game/GrassMat/Materials/IM_GrassMat_Inst1.IM_GrassMat_Inst1"));

    bool bUsingImportedPlateau = false;
    FVector TopScaledExtent(120.0f, 75.0f, 11.0f);

    if (PlateauAsset.Succeeded())
    {
        PlatformMesh->SetStaticMesh(PlateauAsset.Object);
        const FBoxSphereBounds Bounds = PlateauAsset.Object->GetBounds();
        const float SourceWidth = FMath::Max(Bounds.BoxExtent.X * 2.0f, Bounds.BoxExtent.Y * 2.0f);
        const float UniformScale = SourceWidth > KINDA_SMALL_NUMBER ? 260.0f / SourceWidth : 1.0f;

        PlatformMesh->SetRelativeScale3D(FVector(UniformScale));
        const FVector ScaledOrigin = Bounds.Origin * UniformScale;
        TopScaledExtent = Bounds.BoxExtent * UniformScale;
        PlatformMesh->SetRelativeLocation(FVector(
            -ScaledOrigin.X, -ScaledOrigin.Y, -ScaledOrigin.Z + TopScaledExtent.Z));

        PlatformTopSurfaceZ = TopScaledExtent.Z * 2.0f;
        bUsingImportedPlateau = true;

        if (GrassMaterial.Succeeded())
        {
            PlatformMesh->SetMaterial(0, GrassMaterial.Object);
        }
    }
    else
    {
        static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(
            TEXT("/Engine/BasicShapes/Cube.Cube"));
        if (CubeMesh.Succeeded())
        {
            PlatformMesh->SetStaticMesh(CubeMesh.Object);
            PlatformMesh->SetRelativeScale3D(FVector(2.4f, 1.5f, 0.22f));
            PlatformMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 11.0f));
        }
        PlatformTopSurfaceZ = 22.0f;
        TopScaledExtent = FVector(120.0f, 75.0f, 11.0f);
        UE_LOG(LogTemp, Warning, TEXT("Iceland plateau asset not found. Using cube platform fallback."));
    }

    if (ErodedRockAsset.Succeeded() && bUsingImportedPlateau)
    {
        RockMesh->SetStaticMesh(ErodedRockAsset.Object);
        const FBoxSphereBounds RockBounds = ErodedRockAsset.Object->GetBounds();
        const float RockSourceWidth = FMath::Max(RockBounds.BoxExtent.X * 2.0f, RockBounds.BoxExtent.Y * 2.0f);
        const float RockUniformScale = RockSourceWidth > KINDA_SMALL_NUMBER ? 280.0f / RockSourceWidth : 1.0f;

        RockMesh->SetRelativeScale3D(FVector(RockUniformScale));
        const FVector ScaledRockOrigin = RockBounds.Origin * RockUniformScale;
        const FVector ScaledRockExtent = RockBounds.BoxExtent * RockUniformScale;
        RockMesh->SetRelativeLocation(FVector(
            -ScaledRockOrigin.X,
            -ScaledRockOrigin.Y,
            -ScaledRockOrigin.Z - ScaledRockExtent.Z - 12.0f));
    }

    Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("LandingTrigger"));
    Trigger->SetupAttachment(SceneRoot);
    const float TriggerHalfX = bUsingImportedPlateau
        ? FMath::Clamp(TopScaledExtent.X * 0.78f, 70.0f, 115.0f)
        : 112.0f;
    const float TriggerHalfY = bUsingImportedPlateau
        ? FMath::Clamp(TopScaledExtent.Y * 0.78f, 60.0f, 90.0f)
        : 70.0f;

    Trigger->SetBoxExtent(FVector(TriggerHalfX, TriggerHalfY, 5.0f));
    Trigger->SetRelativeLocation(FVector(0.0f, 0.0f, PlatformTopSurfaceZ + 5.0f));
    Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Trigger->SetCollisionObjectType(ECC_WorldDynamic);
    Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Trigger->SetGenerateOverlapEvents(true);

    if (!GrassMaterial.Succeeded())
    {
        UE_LOG(LogTemp, Warning, TEXT("Grass material instance not found; source platform material will be used."));
    }
}

void APlatformBase::BeginPlay()
{
    Super::BeginPlay();
    Trigger->OnComponentBeginOverlap.AddDynamic(this, &APlatformBase::HandleOverlap);
}

void APlatformBase::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    ADoodleCharacter* Character = Cast<ADoodleCharacter>(OtherActor);
    if (!Character || Character->GetVelocity().Z > 0.0f) return;

    Character->Bounce(BounceStrength);

    if (bOneShot)
    {
        SetActorEnableCollision(false);
        SetLifeSpan(0.15f);
    }
}

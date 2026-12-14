#include "PlatformBase.h"

#include "Characters/DoodleCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "WorldGeneration/FloatingIslandMeshBuilder.h"
#include "ProceduralMeshComponent.h"

APlatformBase::APlatformBase()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    IslandMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("FloatingIslandMesh"));
    IslandMesh->SetupAttachment(SceneRoot);
    IslandMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    IslandMesh->SetGenerateOverlapEvents(false);
    IslandMesh->SetCastShadow(true);
    IslandMesh->SetCanEverAffectNavigation(false);

    // Gameplay collision is deliberately separate from the decorative mesh.
    // The thin sensor remains a one-way landing surface; the character can
    // pass through the island while travelling upward.
    Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("LandingTrigger"));
    Trigger->SetupAttachment(SceneRoot);
    Trigger->SetBoxExtent(FVector(140.0f, 96.0f, 10.0f));
    Trigger->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
    Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Trigger->SetCollisionObjectType(ECC_WorldDynamic);
    Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Trigger->SetGenerateOverlapEvents(true);
}

void APlatformBase::BeginPlay()
{
    Super::BeginPlay();
    BuildIslandVisual();
    Trigger->OnComponentBeginOverlap.AddDynamic(this, &APlatformBase::HandleOverlap);
}

void APlatformBase::BuildIslandVisual()
{
    const FVector Location = GetActorLocation();
    const int32 Seed = FMath::FloorToInt(Location.X * 0.17f + Location.Z * 0.53f + Location.Y * 0.11f);

    FFloatingIslandMeshData MeshData;
    FloatingIslandMeshBuilder::Build(164.0f, 118.0f, 96.0f, Seed, 340, MeshData);
    FloatingIslandMeshBuilder::Apply(IslandMesh, MeshData,
        FloatingIslandMeshBuilder::LoadRockMaterial(),
        FloatingIslandMeshBuilder::LoadTurfMaterial(),
        FloatingIslandMeshBuilder::LoadGrassMaterial());
}

void APlatformBase::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    ADoodleCharacter* Character = Cast<ADoodleCharacter>(OtherActor);
    if (!Character || Character->GetVelocity().Z > 0.0f)
    {
        return;
    }

    Character->Bounce(BounceStrength);

    if (bOneShot)
    {
        SetActorEnableCollision(false);
        SetLifeSpan(0.15f);
    }
}

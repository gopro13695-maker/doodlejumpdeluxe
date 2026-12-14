#include "PlatformBase.h"

#include "Characters/DoodleCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "WorldGeneration/FloatingIslandMeshBuilder.h"
#include "ProceduralMeshComponent.h"

APlatformBase::APlatformBase()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    PrimaryActorTick.bStartWithTickEnabled = true;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    IslandMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("FloatingIslandMesh"));
    IslandMesh->SetupAttachment(SceneRoot);
    IslandMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    IslandMesh->SetGenerateOverlapEvents(false);
    IslandMesh->SetCastShadow(true);
    IslandMesh->SetCanEverAffectNavigation(false);

    // A non-blocking sensor handles landings. The player can pass through it
    // from below; the platform only launches the player while descending.
    Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("LandingTrigger"));
    Trigger->SetupAttachment(SceneRoot);
    Trigger->SetBoxExtent(FVector(158.0f, 112.0f, 16.0f));
    Trigger->SetRelativeLocation(FVector(0.0f, 0.0f, 2.0f));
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

    // Ensure overlap state is current before the first gameplay tick.
    Trigger->UpdateOverlaps();
}

void APlatformBase::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!Trigger || !Trigger->IsRegistered())
    {
        return;
    }

    TArray<AActor*> OverlappingActors;
    Trigger->GetOverlappingActors(OverlappingActors, ADoodleCharacter::StaticClass());

    bool bCharacterOverlapping = false;
    for (AActor* OverlappingActor : OverlappingActors)
    {
        ADoodleCharacter* Character = Cast<ADoodleCharacter>(OverlappingActor);
        if (!Character || Character->IsGameOver())
        {
            continue;
        }

        bCharacterOverlapping = true;
        UCharacterMovementComponent* Movement = Character->GetCharacterMovement();

        // Polling the current overlap after physics avoids losing a landing
        // when the player first enters this sensor while moving upward.
        if (!bHasBouncedDuringContact &&
            Movement &&
            Movement->IsFalling() &&
            Character->GetVelocity().Z <= 0.0f)
        {
            bHasBouncedDuringContact = true;
            Character->Bounce(BounceStrength);

            UE_LOG(LogTemp, Verbose, TEXT("PlatformBase: landing bounce triggered on %s."),
                *GetName());

            if (bOneShot)
            {
                SetActorEnableCollision(false);
                SetLifeSpan(0.15f);
            }
            return;
        }
    }

    // Re-arm only after the character has fully left the sensor.
    if (!bCharacterOverlapping)
    {
        bHasBouncedDuringContact = false;
    }
}

void APlatformBase::BuildIslandVisual()
{
    const FVector Location = GetActorLocation();
    const int32 Seed = FMath::FloorToInt(Location.X * 0.17f + Location.Z * 0.53f + Location.Y * 0.11f);

    FFloatingIslandMeshData MeshData;
    FloatingIslandMeshBuilder::Build(180.0f, 132.0f, 112.0f, Seed, 430, MeshData);
    FloatingIslandMeshBuilder::Apply(IslandMesh, MeshData,
        FloatingIslandMeshBuilder::LoadRockMaterial(),
        FloatingIslandMeshBuilder::LoadTurfMaterial(),
        FloatingIslandMeshBuilder::LoadGrassMaterial());
}

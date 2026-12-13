#include "PlatformBase.h"
#include "Characters/DoodleCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

APlatformBase::APlatformBase()
{
    PrimaryActorTick.bCanEverTick = false;

    PlatformMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlatformMesh"));
    SetRootComponent(PlatformMesh);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeMesh.Succeeded())
    {
        PlatformMesh->SetStaticMesh(CubeMesh.Object);
        PlatformMesh->SetRelativeScale3D(FVector(2.4f, 1.5f, 0.22f));
    }

    // The visible platform must not block the character from underneath.
    // Landing is handled by a thin overlap sensor placed on the top surface.
    PlatformMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PlatformMesh->SetGenerateOverlapEvents(false);

    Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("LandingTrigger"));
    Trigger->SetupAttachment(RootComponent);

    // The root mesh is a 100-unit cube scaled to (2.4, 1.5, 0.22).
    // Put a thin sensor at local Z=+50 (the top face of the cube).
    // The trigger inherits the root scale, so its world-space thickness
    // stays small and it does not fill the sides or underside of the platform.
    Trigger->SetBoxExtent(FVector(49.0f, 49.0f, 5.0f));
    Trigger->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f));

    Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Trigger->SetCollisionObjectType(ECC_WorldDynamic);
    Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Trigger->SetGenerateOverlapEvents(true);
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

    // The thin trigger sits on the platform's top face, so a descending
    // character overlaps it only when its capsule reaches the landing surface.
    Character->Bounce(BounceStrength);

    if (bOneShot)
    {
        SetActorEnableCollision(false);
        SetLifeSpan(0.15f);
    }
}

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
    // Landing is handled by the overlap trigger below.
    PlatformMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PlatformMesh->SetGenerateOverlapEvents(false);

    Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("LandingTrigger"));
    Trigger->SetupAttachment(RootComponent);

    // PlatformMesh is scaled (2.4, 1.5, 0.22), and the trigger inherits
    // that scale. These local values make its world-space top align
    // with the top of the platform mesh.
    Trigger->SetBoxExtent(FVector(50.0f, 50.0f, 45.0f));
    Trigger->SetRelativeLocation(FVector(0.0f, 0.0f, 5.0f));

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

    // Only a character that is falling (or momentarily stationary) can land.
    Character->Bounce(BounceStrength);

    if (bOneShot)
    {
        SetActorEnableCollision(false);
        SetLifeSpan(0.15f);
    }
}

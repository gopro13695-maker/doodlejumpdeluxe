#include "PlatformBase.h"
#include "Characters/DoodleCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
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

    // Keep the visual tile non-blocking. Landing is handled only by the thin
    // top sensor, so the character can pass upward through the platform.
    PlatformMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PlatformMesh->SetGenerateOverlapEvents(false);

    // A flat top surface restores the GrassMat look without placing a mountain
    // mesh under every small gameplay platform.
    PlatformTop = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlatformTop"));
    PlatformTop->SetupAttachment(PlatformMesh);
    PlatformTop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PlatformTop->SetGenerateOverlapEvents(false);
    PlatformTop->SetRelativeLocation(FVector(0.0f, 0.0f, 50.75f));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
    if (PlaneMesh.Succeeded())
    {
        PlatformTop->SetStaticMesh(PlaneMesh.Object);
    }

    static ConstructorHelpers::FObjectFinder<UMaterialInterface> GrassMaterial(
        TEXT("/Game/GrassMat/Materials/IM_GrassMat_Inst1.IM_GrassMat_Inst1"));
    if (GrassMaterial.Succeeded())
    {
        PlatformTop->SetMaterial(0, GrassMaterial.Object);
        UE_LOG(LogTemp, Log, TEXT("PlatformBase: loaded GrassMat on %s."), *GrassMaterial.Object->GetPathName());
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("PlatformBase: GrassMat was not found at /Game/GrassMat/Materials/IM_GrassMat_Inst1."));
    }

    Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("LandingTrigger"));
    Trigger->SetupAttachment(RootComponent);

    // The trigger inherits the mesh scale. Its center is placed at the top
    // face of the original 100-unit cube, preserving the tested landing plane.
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

    Character->Bounce(BounceStrength);

    if (bOneShot)
    {
        SetActorEnableCollision(false);
        SetLifeSpan(0.15f);
    }
}

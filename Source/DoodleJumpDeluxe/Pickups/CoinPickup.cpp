#include "CoinPickup.h"
#include "Characters/DoodleCharacter.h"
#include "WorldGeneration/FloatingIslandMeshBuilder.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ACoinPickup::ACoinPickup()
{
    PrimaryActorTick.bCanEverTick = true;
    PickupTrigger = CreateDefaultSubobject<USphereComponent>(TEXT("PickupTrigger"));
    SetRootComponent(PickupTrigger);
    PickupTrigger->SetSphereRadius(75.0f);
    PickupTrigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
    CoinMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoinMesh"));
    CoinMesh->SetupAttachment(RootComponent);
    CoinMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    CoinEmblem = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoinEmblem"));
    CoinEmblem->SetupAttachment(CoinMesh);
    CoinEmblem->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CoinEmblem->SetRelativeLocation(FVector(0.0f, 0.0f, -52.0f));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (CylinderMesh.Succeeded())
    {
        CoinMesh->SetStaticMesh(CylinderMesh.Object);
        CoinMesh->SetRelativeScale3D(FVector(0.42f, 0.42f, 0.085f));
        CoinMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));

        CoinEmblem->SetStaticMesh(CylinderMesh.Object);
        CoinEmblem->SetRelativeScale3D(FVector(0.55f, 0.55f, 0.35f));
        // Inherit the parent coin face rotation so the relief remains flush.
        CoinEmblem->SetRelativeRotation(FRotator::ZeroRotator);
    }
}

void ACoinPickup::BeginPlay()
{
    Super::BeginPlay();

    if (UMaterialInterface* GoldMaterial = FloatingIslandMeshBuilder::LoadGoldMaterial())
    {
        CoinMesh->SetMaterial(0, GoldMaterial);
        CoinEmblem->SetMaterial(0, GoldMaterial);
    }

    PickupTrigger->OnComponentBeginOverlap.AddDynamic(this, &ACoinPickup::HandleOverlap);
}

void ACoinPickup::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    AddActorLocalRotation(FRotator(0.0f, 110.0f * DeltaSeconds, 0.0f));
}

void ACoinPickup::HandleOverlap(UPrimitiveComponent* Component, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
    const FHitResult& SweepResult)
{
    if (ADoodleCharacter* Character = Cast<ADoodleCharacter>(OtherActor))
    {
        Character->AddScore(ScoreValue);
        Destroy();
    }
}
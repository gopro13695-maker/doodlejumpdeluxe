#include "WorldGenerator.h"
#include "Platforms/PlatformBase.h"
#include "Pickups/CoinPickup.h"
#include "Engine/World.h"

AWorldGenerator::AWorldGenerator()
{
    PrimaryActorTick.bCanEverTick = false;
    PlatformClass = APlatformBase::StaticClass();
    CoinClass = ACoinPickup::StaticClass();
}

void AWorldGenerator::BeginPlay()
{
    Super::BeginPlay();
    GenerateInitialPlatforms();
}

void AWorldGenerator::GenerateInitialPlatforms()
{
    if (!PlatformClass || !GetWorld())
    {
        UE_LOG(LogTemp, Warning, TEXT("WorldGenerator: assign PlatformClass in the level."));
        return;
    }

    FRandomStream Random(RandomSeed);
    float PreviousX = GetActorLocation().X;
    for (int32 Index = 0; Index < InitialPlatformCount; ++Index)
    {
        const float Step = Index == 0 ? 0.0f : Random.FRandRange(-HorizontalRange * 0.45f, HorizontalRange * 0.45f);
        const float X = FMath::Clamp(PreviousX + Step,
            GetActorLocation().X - HorizontalRange, GetActorLocation().X + HorizontalRange);
        const float Z = GetActorLocation().Z + Index * VerticalSpacing;
        const FVector PlatformLocation(X, GetActorLocation().Y, Z);
        GetWorld()->SpawnActor<APlatformBase>(PlatformClass,
            FTransform(FRotator::ZeroRotator, PlatformLocation));

        if (CoinClass && Index > 0 && Index % 3 == 1)
        {
            const FVector CoinLocation(X, GetActorLocation().Y, Z + 150.0f);
            GetWorld()->SpawnActor<ACoinPickup>(CoinClass,
                FTransform(FRotator::ZeroRotator, CoinLocation));
        }
        PreviousX = X;
    }
}
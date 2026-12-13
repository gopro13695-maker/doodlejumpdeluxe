#include "WorldGenerator.h"
#include "Platforms/PlatformBase.h"
#include "Engine/World.h"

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
        GetWorld()->SpawnActor<APlatformBase>(PlatformClass,
            FTransform(FRotator::ZeroRotator, FVector(X, GetActorLocation().Y, Z)));
        PreviousX = X;
    }
}
#include "WorldGenerator.h"
#include "Platforms/PlatformBase.h"
#include "Pickups/CoinPickup.h"
#include "Engine/World.h"

AWorldGenerator::AWorldGenerator()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.2f;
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
    RuntimeRandom.Initialize(RandomSeed ^ 0x5A17);
    float PreviousX = GetActorLocation().X;
    for (int32 Index = 0; Index < InitialPlatformCount; ++Index)
    {
        const float Step = Index == 0 ? 0.0f : Random.FRandRange(-HorizontalRange * 0.45f, HorizontalRange * 0.45f);
        const float X = FMath::Clamp(PreviousX + Step,
            GetActorLocation().X - HorizontalRange, GetActorLocation().X + HorizontalRange);
        const float Z = GetActorLocation().Z + Index * VerticalSpacing;
        const FVector PlatformLocation(X, GetActorLocation().Y, Z);
        if (AActor* Platform = GetWorld()->SpawnActor<APlatformBase>(PlatformClass,
            FTransform(FRotator::ZeroRotator, PlatformLocation))) SpawnedActors.Add(Platform);

        if (CoinClass && Index > 0 && Index % 3 == 1)
        {
            const FVector CoinLocation(X, GetActorLocation().Y, Z + 150.0f);
            if (AActor* Coin = GetWorld()->SpawnActor<ACoinPickup>(CoinClass,
                FTransform(FRotator::ZeroRotator, CoinLocation))) SpawnedActors.Add(Coin);
        }
        PreviousX = X;
    }
    PreviousPlatformX = PreviousX;
    NextPlatformZ = GetActorLocation().Z + InitialPlatformCount * VerticalSpacing;
}

void AWorldGenerator::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
    APawn* Player = PlayerController ? PlayerController->GetPawn() : nullptr;
    if (!Player) return;

    const float PlayerZ = Player->GetActorLocation().Z;
    const float TargetTopZ = PlayerZ + 3200.0f;
    while (NextPlatformZ < TargetTopZ)
    {
        SpawnNextPlatform();
    }

    for (int32 Index = SpawnedActors.Num() - 1; Index >= 0; --Index)
    {
        AActor* Actor = SpawnedActors[Index];
        if (!IsValid(Actor) || Actor->GetActorLocation().Z < PlayerZ - 2200.0f)
        {
            if (IsValid(Actor)) Actor->Destroy();
            SpawnedActors.RemoveAtSwap(Index);
        }
    }
}

void AWorldGenerator::SpawnNextPlatform()
{
    if (!PlatformClass || !GetWorld()) return;
    const float Step = RuntimeRandom.FRandRange(-HorizontalRange * 0.45f, HorizontalRange * 0.45f);
    PreviousPlatformX = FMath::Clamp(PreviousPlatformX + Step,
        GetActorLocation().X - HorizontalRange, GetActorLocation().X + HorizontalRange);
    const FVector Location(PreviousPlatformX, GetActorLocation().Y, NextPlatformZ);
    if (AActor* Platform = GetWorld()->SpawnActor<APlatformBase>(PlatformClass,
        FTransform(FRotator::ZeroRotator, Location))) SpawnedActors.Add(Platform);

    if (CoinClass && RuntimeRandom.RandRange(0, 2) == 0)
    {
        const FVector CoinLocation = Location + FVector(0.0f, 0.0f, 150.0f);
        if (AActor* Coin = GetWorld()->SpawnActor<ACoinPickup>(CoinClass,
            FTransform(FRotator::ZeroRotator, CoinLocation))) SpawnedActors.Add(Coin);
    }
    NextPlatformZ += VerticalSpacing;
}
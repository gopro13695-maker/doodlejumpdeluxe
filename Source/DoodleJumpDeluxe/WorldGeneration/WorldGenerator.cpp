#include "WorldGenerator.h"
#include "Platforms/PlatformBase.h"
#include "Platforms/SpringPlatform.h"
#include "Pickups/CoinPickup.h"
#include "SkyIslandBackdrop.h"
#include "Engine/World.h"
#include "EngineUtils.h"

AWorldGenerator::AWorldGenerator()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.2f;
    PlatformClass = APlatformBase::StaticClass();
    SpringPlatformClass = ASpringPlatform::StaticClass();
    CoinClass = ACoinPickup::StaticClass();
}

void AWorldGenerator::BeginPlay()
{
    Super::BeginPlay();
    SpawnBackdropEnvironment();
    GenerateInitialPlatforms();
}

void AWorldGenerator::SpawnBackdropEnvironment()
{
    if (!GetWorld())
    {
        return;
    }

    // Only one distant environment actor is needed for the whole level.
    for (TActorIterator<ASkyIslandBackdrop> It(GetWorld()); It; ++It)
    {
        return;
    }

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    if (!GetWorld()->SpawnActor<ASkyIslandBackdrop>(GetActorLocation(), GetActorRotation(), SpawnParameters))
    {
        UE_LOG(LogTemp, Warning, TEXT("WorldGenerator: failed to create the sky-island backdrop."));
    }
}

void AWorldGenerator::GenerateInitialPlatforms()
{
    if (!PlatformClass || !GetWorld())
    {
        UE_LOG(LogTemp, Warning, TEXT("WorldGenerator: assign PlatformClass in the level."));
        return;
    }

    // Wider authored route for Map 01: Cloud Islands.
    // Keep adjacent horizontal jumps within a practical range.
    const TArray<float> StarterRouteOffsets =
    {
        0.0f, -480.0f, 280.0f, -320.0f, 560.0f, 920.0f,
        250.0f, -520.0f, -100.0f, 700.0f, 130.0f, -820.0f,
        180.0f, 900.0f, -280.0f, -650.0f, 150.0f, 760.0f,
        -500.0f, 420.0f, 30.0f, -690.0f
    };

    FRandomStream RouteRandom(RandomSeed);
    RuntimeRandom.Initialize(RandomSeed ^ 0x5A17);

    const float OriginX = GetActorLocation().X;
    const float OriginY = GetActorLocation().Y;
    // Start the first landing island below the player's feet so the pawn does not begin inside its overlap trigger.
    const float OriginZ = GetActorLocation().Z - 100.0f;
    const float EffectiveHorizontalRange = FMath::Max(HorizontalRange, 560.0f);
    PreviousPlatformX = OriginX;

    for (int32 Index = 0; Index < InitialPlatformCount; ++Index)
    {
        float X = PreviousPlatformX;

        if (Index < StarterRouteOffsets.Num())
        {
            X = OriginX + StarterRouteOffsets[Index];
        }
        else
        {
            const float Step = RouteRandom.FRandRange(-EffectiveHorizontalRange * 0.35f, EffectiveHorizontalRange * 0.35f);
            X = FMath::Clamp(PreviousPlatformX + Step,
                OriginX - EffectiveHorizontalRange, OriginX + EffectiveHorizontalRange);
        }

        const float Z = OriginZ + Index * VerticalSpacing;
        const FVector PlatformLocation(X, OriginY, Z);

        // Platforms 6, 11 and 16 of the authored opening route are springs.
        const bool bUseSpring = (Index == 5 || Index == 10 || Index == 15);
        SpawnPlatformAt(PlatformLocation, bUseSpring);

        // Place four readable coin rewards along the opening route.
        if (CoinClass && (Index == 2 || Index == 7 || Index == 12 || Index == 16))
        {
            const FVector CoinLocation(X, OriginY, Z + 210.0f);
            if (AActor* Coin = GetWorld()->SpawnActor<ACoinPickup>(
                CoinClass, FTransform(FRotator::ZeroRotator, CoinLocation)))
            {
                SpawnedActors.Add(Coin);
            }
        }

        PreviousPlatformX = X;
    }

    NextPlatformZ = OriginZ + InitialPlatformCount * VerticalSpacing;
}

void AWorldGenerator::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
    APawn* Player = PlayerController ? PlayerController->GetPawn() : nullptr;
    if (!Player) return;

    const float PlayerZ = Player->GetActorLocation().Z;
    const float TargetTopZ = PlayerZ + 5100.0f;

    while (NextPlatformZ < TargetTopZ)
    {
        SpawnNextPlatform();
    }

    for (int32 Index = SpawnedActors.Num() - 1; Index >= 0; --Index)
    {
        AActor* Actor = SpawnedActors[Index];
        if (!IsValid(Actor) || Actor->GetActorLocation().Z < PlayerZ - 3000.0f)
        {
            if (IsValid(Actor)) Actor->Destroy();
            SpawnedActors.RemoveAtSwap(Index);
        }
    }
}

void AWorldGenerator::SpawnNextPlatform()
{
    if (!PlatformClass || !GetWorld())
    {
        // Advance the streaming window even if the class was cleared in the editor.
        NextPlatformZ += VerticalSpacing;
        return;
    }

    const float EffectiveHorizontalRange = FMath::Max(HorizontalRange, 560.0f);
    const float Step = RuntimeRandom.FRandRange(-EffectiveHorizontalRange * 0.45f, EffectiveHorizontalRange * 0.45f);
    PreviousPlatformX = FMath::Clamp(PreviousPlatformX + Step,
        GetActorLocation().X - EffectiveHorizontalRange, GetActorLocation().X + EffectiveHorizontalRange);

    const FVector Location(PreviousPlatformX, GetActorLocation().Y, NextPlatformZ);
    const bool bUseSpring = SpringPlatformClass && RuntimeRandom.FRand() < SpringPlatformChance;
    SpawnPlatformAt(Location, bUseSpring);

    if (CoinClass && RuntimeRandom.RandRange(0, 2) == 0)
    {
        const FVector CoinLocation = Location + FVector(0.0f, 0.0f, 210.0f);
        if (AActor* Coin = GetWorld()->SpawnActor<ACoinPickup>(
            CoinClass, FTransform(FRotator::ZeroRotator, CoinLocation)))
        {
            SpawnedActors.Add(Coin);
        }
    }

    NextPlatformZ += VerticalSpacing;
}

void AWorldGenerator::SpawnPlatformAt(const FVector& Location, bool bUseSpringPlatform)
{
    if (!GetWorld()) return;

    const TSubclassOf<APlatformBase> ClassToSpawn =
        (bUseSpringPlatform && SpringPlatformClass) ? SpringPlatformClass : PlatformClass;

    if (!ClassToSpawn) return;

    if (AActor* Platform = GetWorld()->SpawnActor<APlatformBase>(
        ClassToSpawn, FTransform(FRotator::ZeroRotator, Location)))
    {
        SpawnedActors.Add(Platform);
    }
}

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorldGenerator.generated.h"

class APlatformBase;
class ASpringPlatform;
class ACoinPickup;

UCLASS()
class DOODLEJUMPDELUXE_API AWorldGenerator : public AActor
{
    GENERATED_BODY()

public:
    AWorldGenerator();
    virtual void Tick(float DeltaSeconds) override;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, Category="Generation")
    TSubclassOf<APlatformBase> PlatformClass;

    UPROPERTY(EditAnywhere, Category="Generation")
    TSubclassOf<APlatformBase> SpringPlatformClass;

    UPROPERTY(EditAnywhere, Category="Generation")
    TSubclassOf<ACoinPickup> CoinClass;

    UPROPERTY(EditAnywhere, Category="Generation", meta=(ClampMin="2"))
    int32 InitialPlatformCount = 22;

    UPROPERTY(EditAnywhere, Category="Generation", meta=(ClampMin="100.0"))
    float VerticalSpacing = 460.0f;

    UPROPERTY(EditAnywhere, Category="Generation", meta=(ClampMin="0.0"))
    float HorizontalRange = 1450.0f;

    UPROPERTY(EditAnywhere, Category="Generation", meta=(ClampMin="0.0", ClampMax="1.0"))
    float SpringPlatformChance = 0.12f;

    UPROPERTY(EditAnywhere, Category="Generation")
    int32 RandomSeed = 7347;

private:
    void SpawnBackdropEnvironment();
    void GenerateInitialPlatforms();
    void SpawnNextPlatform();
    void SpawnPlatformAt(const FVector& Location, bool bUseSpringPlatform);

    TArray<TObjectPtr<AActor>> SpawnedActors;
    float NextPlatformZ = 0.0f;
    float PreviousPlatformX = 0.0f;
    FRandomStream RuntimeRandom;
};

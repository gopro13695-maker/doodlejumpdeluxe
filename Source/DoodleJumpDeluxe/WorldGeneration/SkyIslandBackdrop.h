#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SkyIslandBackdrop.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UMaterialInterface;
class USceneComponent;
class APawn;

UCLASS()
class DOODLEJUMPDELUXE_API ASkyIslandBackdrop : public AActor
{
    GENERATED_BODY()

public:
    ASkyIslandBackdrop();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

private:
    void BuildAtmosphere();
    void BuildIslandInstances();

    UPROPERTY(VisibleAnywhere, Category="Environment")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, Category="Environment")
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> IslandTopInstances;

    UPROPERTY(VisibleAnywhere, Category="Environment")
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> IslandRockInstances;

    UPROPERTY(VisibleAnywhere, Category="Environment")
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> DistantMountainInstances;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> CloudVolumeMaterial;

    TWeakObjectPtr<APawn> FollowPawn;
    FVector BaseLocation = FVector::ZeroVector;
    FVector InitialPlayerLocation = FVector::ZeroVector;
};

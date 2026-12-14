#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SkyIslandBackdrop.generated.h"

class APawn;
class UHierarchicalInstancedStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class USceneComponent;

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
    void AddDecorativeIsland(const FVector& Location, float RadiusX, float RadiusY,
        float Depth, int32 Seed, int32 GrassBladeCount);
    void AddTower(const FVector& Location, float Height, float Radius, bool bAddWindmill);

    UPROPERTY(VisibleAnywhere, Category="Environment")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, Category="Environment")
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> TowerCylinderInstances;

    UPROPERTY(VisibleAnywhere, Category="Environment")
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> TowerBlockInstances;

    UPROPERTY(VisibleAnywhere, Category="Environment")
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> WindmillBladeInstances;

    UPROPERTY(VisibleAnywhere, Category="Environment")
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> NaturalMountainInstances;

    UPROPERTY(VisibleAnywhere, Category="Environment")
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> CrestInstances;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UProceduralMeshComponent>> DecorativeIslandMeshes;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> RockMaterial;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> GrassMaterial;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInterface> CloudVolumeMaterial;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> CloudDynamicMaterial;

    TWeakObjectPtr<APawn> FollowPawn;
    FVector BaseLocation = FVector::ZeroVector;
    FVector InitialPlayerLocation = FVector::ZeroVector;
};

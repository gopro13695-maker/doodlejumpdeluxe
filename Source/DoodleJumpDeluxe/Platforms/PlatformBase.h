#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PlatformBase.generated.h"

class UBoxComponent;
class UProceduralMeshComponent;
class USceneComponent;

UCLASS()
class DOODLEJUMPDELUXE_API APlatformBase : public AActor
{
    GENERATED_BODY()

public:
    APlatformBase();
    virtual void BeginPlay() override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Platform")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Platform")
    TObjectPtr<UProceduralMeshComponent> IslandMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Platform")
    TObjectPtr<UBoxComponent> Trigger;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Platform")
    float BounceStrength = 1250.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Platform")
    bool bOneShot = false;

private:
    void BuildIslandVisual();

    UFUNCTION()
    void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
        const FHitResult& SweepResult);
};

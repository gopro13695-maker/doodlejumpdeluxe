#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PlatformBase.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class DOODLEJUMPDELUXE_API APlatformBase : public AActor
{
    GENERATED_BODY()

public:
    APlatformBase();
    virtual void BeginPlay() override;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<UBoxComponent> Trigger;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<UStaticMeshComponent> PlatformMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<UStaticMeshComponent> PlatformTop;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Platform")
    float BounceStrength = 1250.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Platform")
    bool bOneShot = false;

    UFUNCTION()
    void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
        const FHitResult& SweepResult);
};

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoinPickup.generated.h"
class USphereComponent;
class UStaticMeshComponent;
class UPrimitiveComponent;

UCLASS()
class DOODLEJUMPDELUXE_API ACoinPickup : public AActor
{
    GENERATED_BODY()
public:
    ACoinPickup();
    virtual void Tick(float DeltaSeconds) override;
protected:
    virtual void BeginPlay() override;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USphereComponent> PickupTrigger;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> CoinMesh;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> CoinEmblem;
    UPROPERTY(EditAnywhere, Category="Pickup")
    int32 ScoreValue = 10;
    UFUNCTION()
    void HandleOverlap(UPrimitiveComponent* Component, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
        const FHitResult& SweepResult);
};
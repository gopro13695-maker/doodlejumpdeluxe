#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DoodleCharacter.generated.h"
class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;

UCLASS()
class DOODLEJUMPDELUXE_API ADoodleCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ADoodleCharacter();
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    void Bounce(float Strength, bool bPerfectLanding = false);
protected:
    virtual void BeginPlay() override;
    void MoveHorizontal(float Value);
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Visual")
    TObjectPtr<UStaticMeshComponent> CharacterVisual;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
    TObjectPtr<UCameraComponent> FollowCamera;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Movement")
    float HorizontalSpeed = 1.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Movement")
    float BaseBounceStrength = 1250.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Movement")
    float MaxHorizontalVelocity = 900.0f;
};
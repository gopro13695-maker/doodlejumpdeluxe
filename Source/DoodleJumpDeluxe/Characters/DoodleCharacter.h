#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DoodleCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UAnimSequence;

UCLASS()
class DOODLEJUMPDELUXE_API ADoodleCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ADoodleCharacter();
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    void Bounce(float Strength, bool bPerfectLanding = false);
    void AddScore(int32 Amount);

    UFUNCTION(BlueprintPure, Category="Score")
    int32 GetScore() const { return Score; }
    UFUNCTION(BlueprintPure, Category="Score")
    int32 GetHighScore() const { return HighScore; }
    UFUNCTION(BlueprintPure, Category="Game")
    bool IsGameOver() const { return bGameOver; }

protected:
    virtual void BeginPlay() override;
    void MoveHorizontal(float Value);
    void TriggerGameOver();
    void SaveHighScore();
    void UpdateCharacterAnimation(float DeltaSeconds);
    void PlayCharacterAnimation(UAnimSequence* Animation, bool bLooping);

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Visual")
    TObjectPtr<USkeletalMeshComponent> CharacterMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Visual")
    TObjectPtr<UStaticMeshComponent> CharacterPlaceholder;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> IdleAnimation;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> JumpAnimation;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> FallAnimation;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> LandAnimation;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> RunAnimation;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> WalkAnimation;
    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> WalkInPlaceAnimation;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Movement")
    float HorizontalSpeed = 0.82f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Movement")
    float BaseBounceStrength = 2200.0f;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Movement")
    float MaxHorizontalVelocity = 850.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Score")
    int32 Score = 0;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Score")
    int32 HighScore = 0;

    float HighestCameraZ = 0.0f;
    float LockedActorYaw = 0.0f;
    UPROPERTY(EditDefaultsOnly, Category="Camera")
    float CameraDeadZone = 200.0f;
    UPROPERTY(EditDefaultsOnly, Category="Game")
    float FallDeathDistance = 1900.0f;

    bool bGameOver = false;
    float LandingAnimationTimer = 0.0f;
    UAnimSequence* CurrentAnimation = nullptr;
    FTimerHandle RestartTimerHandle;
};

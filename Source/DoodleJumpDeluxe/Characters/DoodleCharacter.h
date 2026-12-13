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
    void AddScore(int32 Amount);
    UFUNCTION(BlueprintPure, Category="Score")
    int32 GetScore() const { return Score; }\n    UFUNCTION(BlueprintPure, Category="Score")\n    int32 GetHighScore() const { return HighScore; }
    UFUNCTION(BlueprintPure, Category="Game")
    bool IsGameOver() const { return bGameOver; }
protected:
    virtual void BeginPlay() override;
    void MoveHorizontal(float Value);
    void TriggerGameOver();\n    void SaveHighScore();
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
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Score")
    int32 Score = 0;\n    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Score")\n    int32 HighScore = 0;
    float HighestCameraZ = 0.0f;
    UPROPERTY(EditDefaultsOnly, Category="Camera")
    float CameraDeadZone = 180.0f;
    UPROPERTY(EditDefaultsOnly, Category="Game")
    float FallDeathDistance = 1500.0f;
    bool bGameOver = false;
    FTimerHandle RestartTimerHandle;
};
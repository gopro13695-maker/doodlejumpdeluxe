#include "DoodleCharacter.h"
#include "Game/DoodleSaveGame.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

ADoodleCharacter::ADoodleCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(42.0f, 60.0f);
    GetCapsuleComponent()->SetGenerateOverlapEvents(true);

    GetCharacterMovement()->GravityScale = 2.2f;
    // Keep air steering responsive, but avoid the very loose full-air-control feel.
    GetCharacterMovement()->AirControl = 0.65f;
    // Apply real lateral drag while airborne so the character stops drifting
    // after the player releases the movement key.
    GetCharacterMovement()->FallingLateralFriction = 4.0f;
    GetCharacterMovement()->BrakingDecelerationFalling = 1800.0f;
    GetCharacterMovement()->bConstrainToPlane = true;
    GetCharacterMovement()->SetPlaneConstraintNormal(FVector(0.0f, 1.0f, 0.0f));
    GetCharacterMovement()->bSnapToPlaneAtStart = true;
    bUseControllerRotationYaw = false;

    CharacterVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CharacterVisual"));
    CharacterVisual->SetupAttachment(RootComponent);
    CharacterVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (SphereMesh.Succeeded())
    {
        CharacterVisual->SetStaticMesh(SphereMesh.Object);
        CharacterVisual->SetRelativeLocation(FVector(0.0f, 0.0f, 2.0f));
        CharacterVisual->SetRelativeScale3D(FVector(0.72f, 0.72f, 0.88f));
    }

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 1450.0f;
    CameraBoom->SetRelativeRotation(FRotator(-8.0f, -90.0f, 0.0f));
    CameraBoom->bDoCollisionTest = false;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 4.0f;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom);
}

void ADoodleCharacter::BeginPlay()
{
    Super::BeginPlay();
    HighestCameraZ = GetActorLocation().Z;

    if (UGameplayStatics::DoesSaveGameExist(TEXT("DoodleJumpDeluxe_Save"), 0))
    {
        if (UDoodleSaveGame* SaveData = Cast<UDoodleSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("DoodleJumpDeluxe_Save"), 0)))
        {
            HighScore = SaveData->HighScore;
        }
    }
}

void ADoodleCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bGameOver) return;

    const float CurrentZ = GetActorLocation().Z;
    if (CurrentZ > HighestCameraZ + CameraDeadZone)
    {
        HighestCameraZ = CurrentZ - CameraDeadZone;
    }
    const float CameraOffsetZ = FMath::Max(0.0f, HighestCameraZ - CurrentZ);
    CameraBoom->SetRelativeLocation(FVector(0.0f, 0.0f, CameraOffsetZ));

    FVector& Velocity = GetCharacterMovement()->Velocity;
    // Keep the game controllable even if an older placed instance still has
    // the previous, excessively high serialized maximum.
    const float HorizontalVelocityLimit = FMath::Min(MaxHorizontalVelocity, 650.0f);
    Velocity.X = FMath::Clamp(Velocity.X, -HorizontalVelocityLimit, HorizontalVelocityLimit);

    if (CurrentZ < HighestCameraZ - FallDeathDistance)
    {
        TriggerGameOver();
    }
}

void ADoodleCharacter::TriggerGameOver()
{
    if (bGameOver) return;
    bGameOver = true;
    HighScore = FMath::Max(HighScore, Score);
    SaveHighScore();
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    if (AController* CurrentController = GetController())
    {
        DisableInput(Cast<APlayerController>(CurrentController));
    }

    GetWorldTimerManager().SetTimer(RestartTimerHandle, [this]()
    {
        if (GetWorld())
        {
            const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
            UGameplayStatics::OpenLevel(this, FName(*LevelName));
        }
    }, 3.0f, false);
}

void ADoodleCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ADoodleCharacter::MoveHorizontal);
}

void ADoodleCharacter::MoveHorizontal(float Value)
{
    if (bGameOver || FMath::Abs(Value) <= KINDA_SMALL_NUMBER) return;

    // Move along the camera's screen-right direction, projected onto the
    // X/Z gameplay plane. This keeps A/D and Left/Right intuitive even if
    // the camera yaw changes later.
    FVector MoveDirection = FollowCamera ? FollowCamera->GetRightVector() : FVector::ForwardVector;
    MoveDirection.Y = 0.0f;
    MoveDirection.Z = 0.0f;
    MoveDirection = MoveDirection.GetSafeNormal();

    if (!MoveDirection.IsNearlyZero())
    {
        AddMovementInput(MoveDirection, Value * HorizontalSpeed);
    }
}

void ADoodleCharacter::AddScore(int32 Amount)
{
    if (!bGameOver)
    {
        Score = FMath::Max(0, Score + Amount);
        HighScore = FMath::Max(HighScore, Score);
    }
}

void ADoodleCharacter::Bounce(float Strength, bool bPerfectLanding)
{
    if (bGameOver) return;
    const float FinalStrength = Strength > 0.0f ? Strength : BaseBounceStrength;
    LaunchCharacter(FVector(0.0f, 0.0f, FinalStrength), true, true);
}

void ADoodleCharacter::SaveHighScore()
{
    UDoodleSaveGame* SaveData = Cast<UDoodleSaveGame>(UGameplayStatics::CreateSaveGameObject(UDoodleSaveGame::StaticClass()));
    if (!SaveData) return;

    SaveData->HighScore = FMath::Max(HighScore, Score);
    UGameplayStatics::SaveGameToSlot(SaveData, TEXT("DoodleJumpDeluxe_Save"), 0);
}

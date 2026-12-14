#include "DoodleCharacter.h"
#include "Game/DoodleSaveGame.h"
#include "WorldGeneration/SkyIslandBackdrop.h"
#include "WorldGeneration/WorldGenerator.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ADoodleCharacter::ADoodleCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(42.0f, 60.0f);
    GetCapsuleComponent()->SetGenerateOverlapEvents(true);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);

    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->GravityScale = 1.55f;
    Movement->AirControl = 0.68f;
    Movement->MaxAcceleration = 2700.0f;
    Movement->MaxWalkSpeed = 900.0f;
    Movement->FallingLateralFriction = 2.9f;
    Movement->BrakingDecelerationFalling = 1850.0f;
    Movement->bOrientRotationToMovement = false;
    Movement->bUseControllerDesiredRotation = false;
    Movement->bConstrainToPlane = true;
    Movement->SetPlaneConstraintNormal(FVector(0.0f, 1.0f, 0.0f));
    Movement->bSnapToPlaneAtStart = true;
    bUseControllerRotationYaw = false;

    CharacterMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CharacterMesh"));
    CharacterMesh->SetupAttachment(RootComponent);
    CharacterMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CharacterMesh->SetGenerateOverlapEvents(false);
    CharacterMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -66.0f));
    CharacterMesh->SetRelativeScale3D(FVector(1.12f));

    static ConstructorHelpers::FObjectFinder<USkeletalMesh> ManzanitoMesh(
        TEXT("/Game/Manzanito/SkeletalMeshes/SKM_Manzanito.SKM_Manzanito"));
    if (ManzanitoMesh.Succeeded())
    {
        CharacterMesh->SetSkeletalMesh(ManzanitoMesh.Object);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("Manzanito skeletal mesh was not found. Using placeholder sphere."));
    }

    CharacterPlaceholder = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CharacterPlaceholder"));
    CharacterPlaceholder->SetupAttachment(RootComponent);
    CharacterPlaceholder->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CharacterPlaceholder->SetGenerateOverlapEvents(false);

    if (ManzanitoMesh.Succeeded())
    {
        CharacterPlaceholder->SetVisibility(false);
        CharacterPlaceholder->SetHiddenInGame(true);
    }
    else
    {
        static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(
            TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        if (SphereMesh.Succeeded())
        {
            CharacterPlaceholder->SetStaticMesh(SphereMesh.Object);
            CharacterPlaceholder->SetRelativeLocation(FVector(0.0f, 0.0f, 2.0f));
            CharacterPlaceholder->SetRelativeScale3D(FVector(0.72f, 0.72f, 0.88f));
        }
    }

    static ConstructorHelpers::FObjectFinder<UPhysicsAsset> ManzanitoPhysics(
        TEXT("/Game/Manzanito/Physics/PH_Manzanito.PH_Manzanito"));
    if (ManzanitoPhysics.Succeeded())
    {
        CharacterMesh->SetPhysicsAsset(ManzanitoPhysics.Object);
    }

    static ConstructorHelpers::FObjectFinder<UAnimSequence> IdleAnim(
        TEXT("/Game/Manzanito/Animations/AS_Idle.AS_Idle"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> JumpAnim(
        TEXT("/Game/Manzanito/Animations/AS_Jump.AS_Jump"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> FallAnim(
        TEXT("/Game/Manzanito/Animations/AS_Fall_Loop.AS_Fall_Loop"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> LandAnim(
        TEXT("/Game/Manzanito/Animations/AS_Land.AS_Land"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> RunAnim(
        TEXT("/Game/Manzanito/Animations/AS_Run_Fwd.AS_Run_Fwd"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkAnim(
        TEXT("/Game/Manzanito/Animations/AS_Walk_Fwd.AS_Walk_Fwd"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkInPlaceAnim(
        TEXT("/Game/Manzanito/Animations/AS_Walk_InPlace.AS_Walk_InPlace"));

    if (IdleAnim.Succeeded()) IdleAnimation = IdleAnim.Object;
    if (JumpAnim.Succeeded()) JumpAnimation = JumpAnim.Object;
    if (FallAnim.Succeeded()) FallAnimation = FallAnim.Object;
    if (LandAnim.Succeeded()) LandAnimation = LandAnim.Object;
    if (RunAnim.Succeeded()) RunAnimation = RunAnim.Object;
    if (WalkAnim.Succeeded()) WalkAnimation = WalkAnim.Object;
    if (WalkInPlaceAnim.Succeeded()) WalkInPlaceAnimation = WalkInPlaceAnim.Object;

    if (CharacterMesh->GetSkeletalMeshAsset())
    {
        CharacterMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        if (IdleAnimation)
        {
            CharacterMesh->PlayAnimation(IdleAnimation, true);
            CurrentAnimation = IdleAnimation;
        }
    }

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 850.0f;
    CameraBoom->SetRelativeRotation(FRotator(-9.0f, -90.0f, 0.0f));
    CameraBoom->bDoCollisionTest = false;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 6.5f;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom);
    FollowCamera->bConstrainAspectRatio = true;
    FollowCamera->AspectRatio = 0.90f;
    FollowCamera->SetFieldOfView(68.0f);
}

void ADoodleCharacter::BeginPlay()
{
    Super::BeginPlay();
    HighestCameraZ = GetActorLocation().Z;
    LockedActorYaw = GetActorRotation().Yaw;

    // Always create the distant environment when gameplay starts, even if
    // this particular level does not contain a WorldGenerator actor.
    if (UWorld* World = GetWorld())
    {
        bool bBackdropAlreadyExists = false;
        for (TActorIterator<ASkyIslandBackdrop> It(World); It; ++It)
        {
            bBackdropAlreadyExists = true;
            break;
        }

        if (!bBackdropAlreadyExists)
        {
            FActorSpawnParameters SpawnParameters;
            SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

            if (World->SpawnActor<ASkyIslandBackdrop>(
                GetActorLocation(), GetActorRotation(), SpawnParameters))
            {
                UE_LOG(LogTemp, Log, TEXT("DoodleCharacter: sky-island backdrop spawned."));
            }
            else
            {
                UE_LOG(LogTemp, Error, TEXT("DoodleCharacter: failed to spawn sky-island backdrop."));
            }
        }
        else
        {
            UE_LOG(LogTemp, Log, TEXT("DoodleCharacter: sky-island backdrop already exists."));
        }

        // The level map is not required to contain a manually placed generator.
        // Create one at the player start when the map has none, so the opening
        // route and the endless platform stream are always available.
        bool bWorldGeneratorAlreadyExists = false;
        for (TActorIterator<AWorldGenerator> It(World); It; ++It)
        {
            bWorldGeneratorAlreadyExists = true;
            break;
        }

        if (!bWorldGeneratorAlreadyExists)
        {
            FActorSpawnParameters GeneratorSpawnParameters;
            GeneratorSpawnParameters.SpawnCollisionHandlingOverride =
                ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

            if (World->SpawnActor<AWorldGenerator>(
                GetActorLocation(), FRotator::ZeroRotator, GeneratorSpawnParameters))
            {
                UE_LOG(LogTemp, Log, TEXT("DoodleCharacter: world generator spawned automatically."));
            }
            else
            {
                UE_LOG(LogTemp, Error, TEXT("DoodleCharacter: failed to spawn world generator."));
            }
        }
        else
        {
            UE_LOG(LogTemp, Log, TEXT("DoodleCharacter: world generator already exists."));
        }
    }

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

    // Keep the camera heading fixed; horizontal input must not spin the world view.
    const FRotator LockedRotation(0.0f, LockedActorYaw, 0.0f);
    if (!GetActorRotation().Equals(LockedRotation, 0.05f))
    {
        SetActorRotation(LockedRotation);
    }

    const float CurrentZ = GetActorLocation().Z;
    if (CurrentZ > HighestCameraZ + CameraDeadZone)
    {
        HighestCameraZ = CurrentZ - CameraDeadZone;
    }
    const float CameraOffsetZ = FMath::Max(0.0f, HighestCameraZ - CurrentZ);
    CameraBoom->SetRelativeLocation(FVector(0.0f, 0.0f, CameraOffsetZ));

    FVector& Velocity = GetCharacterMovement()->Velocity;
    Velocity.X = FMath::Clamp(Velocity.X, -MaxHorizontalVelocity, MaxHorizontalVelocity);

    UpdateCharacterAnimation(DeltaSeconds);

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

    if (LandAnimation)
    {
        LandingAnimationTimer = FMath::Clamp(LandAnimation->GetPlayLength() * 0.35f, 0.12f, 0.22f);
        PlayCharacterAnimation(LandAnimation, false);
    }

    const float FinalStrength = Strength > 0.0f ? Strength : BaseBounceStrength;
    LaunchCharacter(FVector(0.0f, 0.0f, FinalStrength), true, true);
}

void ADoodleCharacter::PlayCharacterAnimation(UAnimSequence* Animation, bool bLooping)
{
    if (!CharacterMesh || !Animation || CurrentAnimation == Animation) return;

    CharacterMesh->PlayAnimation(Animation, bLooping);
    CurrentAnimation = Animation;
}

void ADoodleCharacter::UpdateCharacterAnimation(float DeltaSeconds)
{
    if (!CharacterMesh || !CharacterMesh->GetSkeletalMeshAsset()) return;

    if (LandingAnimationTimer > 0.0f)
    {
        LandingAnimationTimer = FMath::Max(0.0f, LandingAnimationTimer - DeltaSeconds);
        PlayCharacterAnimation(LandAnimation, false);
        return;
    }

    const FVector Velocity = GetVelocity();
    if (Velocity.Z > 100.0f && JumpAnimation)
    {
        PlayCharacterAnimation(JumpAnimation, true);
        return;
    }

    if (Velocity.Z < -100.0f && FallAnimation)
    {
        PlayCharacterAnimation(FallAnimation, true);
        return;
    }

    const float HorizontalVelocity = FMath::Abs(Velocity.X);
    if (HorizontalVelocity > 80.0f)
    {
        if (HorizontalVelocity > 520.0f && RunAnimation)
        {
            PlayCharacterAnimation(RunAnimation, true);
        }
        else if (WalkInPlaceAnimation)
        {
            PlayCharacterAnimation(WalkInPlaceAnimation, true);
        }
        else if (WalkAnimation)
        {
            PlayCharacterAnimation(WalkAnimation, true);
        }
        return;
    }

    PlayCharacterAnimation(IdleAnimation, true);
}

void ADoodleCharacter::SaveHighScore()
{
    UDoodleSaveGame* SaveData = Cast<UDoodleSaveGame>(UGameplayStatics::CreateSaveGameObject(UDoodleSaveGame::StaticClass()));
    if (!SaveData) return;

    SaveData->HighScore = FMath::Max(HighScore, Score);
    UGameplayStatics::SaveGameToSlot(SaveData, TEXT("DoodleJumpDeluxe_Save"), 0);
}

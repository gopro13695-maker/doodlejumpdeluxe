#include "SpringPlatform.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "WorldGeneration/FloatingIslandMeshBuilder.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ASpringPlatform::ASpringPlatform()
{
    BounceStrength = 1900.0f;

    // Land on the spring's top pad rather than on the island hidden below it.
    Trigger->SetBoxExtent(FVector(47.0f, 39.0f, 9.0f));
    Trigger->SetRelativeLocation(FVector(0.0f, 0.0f, 91.0f));

    SpringCoil = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("SpringCoil"));
    SpringCoil->SetupAttachment(RootComponent);
    SpringCoil->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SpringCoil->SetGenerateOverlapEvents(false);
    SpringCoil->SetCastShadow(true);

    SpringPad = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpringPad"));
    SpringPad->SetupAttachment(RootComponent);
    SpringPad->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (CylinderMesh.Succeeded())
    {
        SpringPad->SetStaticMesh(CylinderMesh.Object);
        SpringPad->SetRelativeLocation(FVector(0.0f, 0.0f, 86.0f));
        SpringPad->SetRelativeScale3D(FVector(0.62f, 0.62f, 0.13f));
    }
}

void ASpringPlatform::BeginPlay()
{
    Super::BeginPlay();
    BuildSpringCoil();

    if (SpringPad)
    {
        SpringPad->SetMaterial(0, FloatingIslandMeshBuilder::LoadRedMaterial());
    }
}

void ASpringPlatform::BuildSpringCoil()
{
    if (!SpringCoil)
    {
        return;
    }

    const int32 Turns = 5;
    const int32 StepsPerTurn = 24;
    const int32 CrossSectionSegments = 10;
    const int32 PathSteps = Turns * StepsPerTurn;
    const float CoilRadius = 24.0f;
    const float WireRadius = 4.0f;
    const float CoilHeight = 75.0f;

    TArray<FVector> Vertices;
    TArray<int32> Triangles;
    TArray<FVector2D> UVs;
    TArray<FLinearColor> Colors;
    TArray<FVector> Normals;

    for (int32 Step = 0; Step <= PathSteps; ++Step)
    {
        const float T = static_cast<float>(Step) / PathSteps;
        const float Angle = T * Turns * 2.0f * PI;
        const FVector Radial(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
        const FVector Tangent(
            -FMath::Sin(Angle) * Turns * 2.0f * PI * CoilRadius,
            FMath::Cos(Angle) * Turns * 2.0f * PI * CoilRadius,
            CoilHeight);
        const FVector Binormal = FVector::CrossProduct(Tangent.GetSafeNormal(), Radial).GetSafeNormal();
        const FVector Center = FVector(Radial.X * CoilRadius, Radial.Y * CoilRadius, 8.0f + T * CoilHeight);

        for (int32 Side = 0; Side < CrossSectionSegments; ++Side)
        {
            const float SideAngle = 2.0f * PI * Side / CrossSectionSegments;
            const FVector Offset = (Radial * FMath::Cos(SideAngle) + Binormal * FMath::Sin(SideAngle)) * WireRadius;
            Vertices.Add(Center + Offset);
            UVs.Add(FVector2D(T * Turns, static_cast<float>(Side) / CrossSectionSegments));
            Colors.Add(FLinearColor::White);
        }
    }

    for (int32 Step = 0; Step < PathSteps; ++Step)
    {
        for (int32 Side = 0; Side < CrossSectionSegments; ++Side)
        {
            const int32 NextSide = (Side + 1) % CrossSectionSegments;
            const int32 A = Step * CrossSectionSegments + Side;
            const int32 B = Step * CrossSectionSegments + NextSide;
            const int32 C = (Step + 1) * CrossSectionSegments + Side;
            const int32 D = (Step + 1) * CrossSectionSegments + NextSide;

            Triangles.Add(A); Triangles.Add(C); Triangles.Add(B);
            Triangles.Add(B); Triangles.Add(C); Triangles.Add(D);
        }
    }

    Normals.Init(FVector::ZeroVector, Vertices.Num());
    for (int32 Index = 0; Index + 2 < Triangles.Num(); Index += 3)
    {
        const int32 A = Triangles[Index];
        const int32 B = Triangles[Index + 1];
        const int32 C = Triangles[Index + 2];
        const FVector N = FVector::CrossProduct(Vertices[B] - Vertices[A], Vertices[C] - Vertices[A]).GetSafeNormal();
        Normals[A] += N;
        Normals[B] += N;
        Normals[C] += N;
    }
    for (FVector& Normal : Normals) Normal = Normal.GetSafeNormal();

    const TArray<FProcMeshTangent> EmptyTangents;
    SpringCoil->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs,
        Colors, EmptyTangents, false);
    SpringCoil->SetMaterial(0, FloatingIslandMeshBuilder::LoadMetalMaterial());
}

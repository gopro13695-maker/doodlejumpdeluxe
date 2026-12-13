#include "SpringPlatform.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ASpringPlatform::ASpringPlatform()
{
    BounceStrength = 1900.0f;
    SpringVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SpringVisual"));
    SpringVisual->SetupAttachment(RootComponent);
    SpringVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SpringVisual->SetGenerateOverlapEvents(false);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (CylinderMesh.Succeeded())
    {
        SpringVisual->SetStaticMesh(CylinderMesh.Object);
        SpringVisual->SetRelativeLocation(FVector(0.0f, 0.0f, GetTopSurfaceZ() + 35.0f));
        SpringVisual->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.52f));
    }
}

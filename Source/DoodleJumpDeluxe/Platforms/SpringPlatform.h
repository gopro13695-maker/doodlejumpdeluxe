#pragma once

#include "CoreMinimal.h"
#include "Platforms/PlatformBase.h"
#include "SpringPlatform.generated.h"

class UProceduralMeshComponent;
class UStaticMeshComponent;

UCLASS()
class DOODLEJUMPDELUXE_API ASpringPlatform : public APlatformBase
{
    GENERATED_BODY()

public:
    ASpringPlatform();
    virtual void BeginPlay() override;

protected:
    UPROPERTY(VisibleAnywhere, Category="Spring")
    TObjectPtr<UProceduralMeshComponent> SpringCoil;

    UPROPERTY(VisibleAnywhere, Category="Spring")
    TObjectPtr<UStaticMeshComponent> SpringPad;

private:
    void BuildSpringCoil();
};

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DoodleHUD.generated.h"

UCLASS()
class DOODLEJUMPDELUXE_API ADoodleHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
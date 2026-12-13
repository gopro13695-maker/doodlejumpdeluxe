#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "DoodleSaveGame.generated.h"

UCLASS()
class DOODLEJUMPDELUXE_API UDoodleSaveGame : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(VisibleAnywhere, Category="Save")
    int32 HighScore = 0;
};

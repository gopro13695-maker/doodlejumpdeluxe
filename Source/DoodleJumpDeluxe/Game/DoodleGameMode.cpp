#include "DoodleGameMode.h"
#include "Characters/DoodleCharacter.h"
#include "UI/DoodleHUD.h"

ADoodleGameMode::ADoodleGameMode()
{
    DefaultPawnClass = ADoodleCharacter::StaticClass();
    HUDClass = ADoodleHUD::StaticClass();
}
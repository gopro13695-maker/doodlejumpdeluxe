#include "DoodleGameMode.h"
#include "Characters/DoodleCharacter.h"

ADoodleGameMode::ADoodleGameMode()
{
    DefaultPawnClass = ADoodleCharacter::StaticClass();
}
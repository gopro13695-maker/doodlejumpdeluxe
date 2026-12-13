#include "DoodleHUD.h"
#include "Characters/DoodleCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

void ADoodleHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;

    const ADoodleCharacter* Character = Cast<ADoodleCharacter>(GetOwningPawn());
    const int32 CurrentScore = Character ? Character->GetScore() : 0;

    const FString ScoreText = FString::Printf(TEXT("SCORE  %06d"), CurrentScore);
    FCanvasTextItem TextItem(FVector2D(42.0f, 34.0f), FText::FromString(ScoreText),
        GEngine->GetLargeFont(), FLinearColor::White);
    TextItem.EnableShadow(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
    Canvas->DrawItem(TextItem);
}
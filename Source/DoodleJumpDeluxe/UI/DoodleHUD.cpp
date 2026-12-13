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
    FCanvasTextItem ScoreItem(FVector2D(42.0f, 34.0f), FText::FromString(ScoreText),
        GEngine->GetLargeFont(), FLinearColor::White);
    ScoreItem.EnableShadow(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
    Canvas->DrawItem(ScoreItem);

    const int32 BestScore = Character ? Character->GetHighScore() : 0;
    const FString BestText = FString::Printf(TEXT("BEST  %06d"), BestScore);
    FCanvasTextItem BestItem(FVector2D(42.0f, 68.0f), FText::FromString(BestText),
        GEngine->GetSmallFont(), FLinearColor(1.0f, 0.82f, 0.42f));
    BestItem.EnableShadow(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
    Canvas->DrawItem(BestItem);

    if (Character && Character->IsGameOver())
    {
        const FString GameOverText = TEXT("GAME OVER");
        const FString RestartText = FString::Printf(TEXT("FINAL SCORE  %06d    RESTARTING..."), CurrentScore);
        FCanvasTextItem TitleItem(FVector2D(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.44f),
            FText::FromString(GameOverText), GEngine->GetLargeFont(), FLinearColor(1.0f, 0.72f, 0.28f));
        TitleItem.bCentreX = true;
        TitleItem.bCentreY = true;
        TitleItem.EnableShadow(FLinearColor::Black);
        Canvas->DrawItem(TitleItem);

        FCanvasTextItem DetailItem(FVector2D(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.52f),
            FText::FromString(RestartText), GEngine->GetSmallFont(), FLinearColor::White);
        DetailItem.bCentreX = true;
        DetailItem.bCentreY = true;
        Canvas->DrawItem(DetailItem);
    }
}
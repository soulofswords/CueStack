#include "PlaytestHud.h"

#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "LevelBuilder.h"
#include "PlaytestSubsystem.h"

APlaytestHud::APlaytestHud()
{
	PrimaryActorTick.bCanEverTick = true;
}

void APlaytestHud::DrawHUD()
{
	Super::DrawHUD();

	const UPlaytestSubsystem* Playtest = GetWorld()->GetSubsystem<UPlaytestSubsystem>();
	if (!Canvas || !Playtest)
	{
		return;
	}

	FString Text = FString::Printf(TEXT("PLAYTEST  frame %d  restarts %d  falls %d"),
		Playtest->GetFrameCount(), Playtest->GetRestarts(), Playtest->GetFalls());

	if (Playtest->IsVictory())
	{
		Text += TEXT("   EXIT REACHED");
	}

	DrawText(Text, FLinearColor(1.f, 0.85f, 0.2f), 32.f, 32.f, nullptr, 1.6f);
}

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "PlaytestGameMode.generated.h"

/**
 * Hosts one automated run: places the agent's body even when the session never logged a player in, then ends
 * the session once the run is over.
 */
UCLASS()
class CUESTACK_API APlaytestGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	APlaytestGameMode();

	virtual void StartPlay() override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Set on the mode's defaults; a headless session otherwise parks the player unpossessed forever. */
	UPROPERTY(EditDefaultsOnly, Category = "Playtest")
	bool bDoNotResetOnBadPawn = true;

	/** How long the session lingers after a run, so the last frames of it can be watched or recorded. */
	UPROPERTY(EditDefaultsOnly, Category = "Playtest")
	float QuitDelaySeconds = 1.f;

private:
	void SpawnAgentBody(APlayerController* Player);

	bool bQuitRequested = false;
	bool bReportedLostBody = false;
	float QuitDelay = 0.f;
};

#include "PlaytestGameMode.h"

#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "LevelBuilder.h"
#include "PlaytestCharacter.h"
#include "PlaytestHud.h"
#include "PlaytestSubsystem.h"

APlaytestGameMode::APlaytestGameMode()
{
	DefaultPawnClass = APlaytestCharacter::StaticClass();
	HUDClass = APlaytestHud::StaticClass();
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
}

void APlaytestGameMode::StartPlay()
{
	Super::StartPlay();

	UPlaytestSubsystem* Playtest = GetWorld()->GetSubsystem<UPlaytestSubsystem>();
	for (TActorIterator<ALevelBuilder> It(GetWorld()); It; ++It)
	{
		if (Playtest)
		{
			Playtest->RegisterBuilder(*It);
		}
	}

	APlayerController* Player = UGameplayStatics::GetPlayerController(this, 0);
	if (Player)
	{
		Player->bShowMouseCursor = false;
		Player->SetInputMode(FInputModeGameOnly());
	}

	UE_LOG(LogTemp, Warning, TEXT("playtest session: controls=%d pawn=%s"),
		Player != nullptr, *GetNameSafe(Player ? Player->GetPawn() : nullptr));
}

void APlaytestGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	// A headless session keeps postponing the pawn step of the usual join, so give the body anyway.
	SpawnAgentBody(NewPlayer);
}

void APlaytestGameMode::SpawnAgentBody(APlayerController* Player)
{
	if (!Player || !DefaultPawnClass || Player->GetPawn())
	{
		return;
	}

	Super::HandleStartingNewPlayer_Implementation(Player);

	if (const APawn* Pawn = Player->GetPawn())
	{
		UE_LOG(LogTemp, Warning, TEXT("agent body %s at %s"), *Pawn->GetName(), *Pawn->GetActorLocation().ToString());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("no agent body for %s"), *Player->GetName());
	}
}

void APlaytestGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Body gone (killed, fell out of the world, or the controller gave up on it): restarted runs get a new one.
	APlayerController* Player = UGameplayStatics::GetPlayerController(this, 0);
	if (Player && !Player->GetPawn())
	{
		if (!bReportedLostBody)
		{
			bReportedLostBody = true;
			UE_LOG(LogTemp, Warning, TEXT("agent body lost, giving the controller a new one"));
		}
		SpawnAgentBody(Player);
	}
	else
	{
		bReportedLostBody = false;
	}

	// Runs end inside the agent controller, which writes the result file first. This only waits for it.
	if (!bQuitRequested)
	{
		const UPlaytestSubsystem* Playtest = GetWorld()->GetSubsystem<UPlaytestSubsystem>();
		if (!Playtest || !Playtest->IsRunOver())
		{
			return;
		}

		UE_LOG(LogTemp, Warning, TEXT("run over, ending the session"));
		bQuitRequested = true;
		QuitDelay = 0.f;
		return;
	}

	QuitDelay += DeltaSeconds;
	if (QuitDelay >= QuitDelaySeconds)
	{
		UKismetSystemLibrary::QuitGame(GetWorld(), nullptr, EQuitPreference::Quit, false);
	}
}
